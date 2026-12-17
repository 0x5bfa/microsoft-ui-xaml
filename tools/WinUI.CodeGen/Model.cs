// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using System.Reflection;
using System.Reflection.Metadata;
using System.Text.RegularExpressions;

namespace WinUI.CodeGen;

internal sealed record Property(
    string Name, string Type, bool Writable, string? AttachedTarget, bool ExcludeFromVisualTree,
    string? Default, string? Validate, bool HasIdentifier, bool HasInstance);

internal sealed record RuntimeClass(string Name, string Base, IReadOnlyList<Property> Properties,
    IReadOnlySet<string> PublicSetters)
{
    public string ShortName => Name[(Name.LastIndexOf('.') + 1)..];
    public string Namespace => "winrt::" + Name[..Name.LastIndexOf('.')].Replace(".", "::");
    public string Implementation => $"{Namespace}::implementation::{ShortName}";
}

internal static class Model
{
    private const string Build = "Microsoft.UI.Xaml.Build.";
    private const string Excluded = Build + "ExcludeFromVisualTreeAttribute";
    private const string Default = Build + "DefaultValueAttribute";
    private const string Mux = "Microsoft.UI.Xaml.CustomAttributes.MUXProperty";
    private const string Identifier = "Microsoft.UI.Xaml.DependencyProperty";

    internal static void CheckAuthoringPair(Winmd contract, Winmd internalMetadata)
    {
        // Reject leaked attributes even if the public and private files are identical.
        foreach (var metadata in new[] { contract, internalMetadata })
        {
            foreach (var handle in metadata.Reader.TypeDefinitions)
            {
                string name = metadata.Name(handle);
                if (name.StartsWith(Build, StringComparison.Ordinal) && (metadata == contract || name is not (Excluded or Default)))
                    throw new InvalidDataException($"Unexpected authoring type {name}");
            }
        }
        var expected = Contract.Describe(contract);
        var actual = Contract.Describe(internalMetadata, Excluded, Default);
        using var a = actual.GetEnumerator();
        foreach (var line in expected)
        {
            if (line.Contains("[" + Build, StringComparison.Ordinal) || !a.MoveNext() || line != a.Current)
                throw new InvalidDataException($"Authoring changes the public contract at {line}");
        }
        if (a.MoveNext()) throw new InvalidDataException($"Unexpected declaration {a.Current}");
    }

    internal static RuntimeClass Read(Winmd source, TypeDefinitionHandle handle, bool internalFields = false)
    {
        var md = source.Reader;
        var type = md.GetTypeDefinition(handle);
        string owner = source.Name(handle);
        var properties = type.GetProperties().ToDictionary(p => source.Text(md.GetPropertyDefinition(p).Name), StringComparer.Ordinal);
        var methods = type.GetMethods().Select(md.GetMethodDefinition)
            .Where(m => m.Attributes.HasFlag(MethodAttributes.Static)).ToLookup(m => source.Text(m.Name), StringComparer.Ordinal);
        bool IsStatic(MethodDefinitionHandle method) => !method.IsNil && md.GetMethodDefinition(method).Attributes.HasFlag(MethodAttributes.Static);

        IEnumerable<(string Name, BlobHandle Payload)> Attributes(PropertyDefinitionHandle p)
        {
            if (p.IsNil) yield break;
            var accessors = md.GetPropertyDefinition(p).GetAccessors();
            foreach (EntityHandle member in new EntityHandle[] { p, accessors.Getter, accessors.Setter })
            {
                if (member.IsNil) continue;
                foreach (var attr in source.Attributes(member)) yield return attr;
            }
        }

        // MIDL encodes the authoring value as a named field, and may repeat it
        // on a property and its accessors. Never use reflection on the input.
        string? Value(IEnumerable<(string Name, BlobHandle Payload)> attrs, string name, string member)
        {
            string? value = null;
            foreach (var (_, payload) in attrs.Where(a => a.Name == name))
            {
                var data = md.GetBlobReader(payload);
                if (data.ReadUInt16() != 1) throw new InvalidDataException($"{member}: invalid attribute {name}");
                int fields = data.ReadUInt16();
                string text;
                if (fields == 0) text = "";
                else if (fields == 1 && data.ReadByte() == 0x53 && data.ReadByte() == 0x0e && data.ReadSerializedString() == "value")
                    text = data.ReadSerializedString() ?? throw new InvalidDataException($"{member}: null {name}");
                else throw new InvalidDataException($"{member}: invalid payload for {name}");
                if (data.RemainingBytes != 0 || (value != null && value != text))
                    throw new InvalidDataException($"{member}: conflicting or invalid {name}");
                value = text;
            }
            return value;
        }

        var fields = new List<Property>();
        var setters = new HashSet<string>(StringComparer.Ordinal);
        bool allFields = internalFields || source.Attributes(handle).Any(a => a.Name == Mux + "NeedsDependencyPropertyFieldAttribute");
        var members = new SortedSet<string>(StringComparer.Ordinal);
        foreach (var (name, ph) in properties)
        {
            var p = md.GetPropertyDefinition(ph);
            var access = p.GetAccessors();
            if (!access.Setter.IsNil && !IsStatic(access.Setter) &&
                (md.GetMethodDefinition(access.Setter).Attributes & MethodAttributes.MemberAccessMask) == MethodAttributes.Public)
                setters.Add(name);
            if (name.EndsWith("Property", StringComparison.Ordinal) && p.DecodeSignature(source, null).ReturnType == Identifier && IsStatic(access.Getter))
            {
                if (!access.Setter.IsNil) throw new InvalidDataException($"{owner}.{name}: mutable DP identifier");
                members.Add(name[..^8]);
            }
            else if (!IsStatic(access.Getter) && (allFields || Attributes(ph).Any(a => a.Name == Mux + "NeedsDependencyPropertyFieldAttribute")))
                members.Add(name);
        }
        foreach (string name in members)
        {
            string member = owner + "." + name;
            bool identifier = properties.TryGetValue(name + "Property", out var marker);
            bool hasValue = properties.TryGetValue(name, out var value);
            var attrs = Attributes(marker).Concat(Attributes(value)).ToArray();
            var get = methods["Get" + name].ToArray();
            var set = methods["Set" + name].ToArray();
            string? target = null;
            string valueType;
            bool writable;
            if (get.Length == 1)
            {
                var signature = get[0].DecodeSignature(source, null);
                if (signature.ParameterTypes.Length != 1 || signature.ReturnType == "Void" || set.Length > 1)
                    throw new InvalidDataException($"{member}: invalid attached getter");
                valueType = signature.ReturnType;
                target = signature.ParameterTypes[0];
                writable = set.Length == 1;
                if (writable)
                {
                    var setter = set[0].DecodeSignature(source, null);
                    if (setter.ReturnType != "Void" || !setter.ParameterTypes.SequenceEqual(new[] { target, valueType }))
                        throw new InvalidDataException($"{member}: attached setter does not match getter");
                }
            }
            else if (hasValue && get.Length == 0 && set.Length == 0)
            {
                var p = md.GetPropertyDefinition(value);
                var access = p.GetAccessors();
                if (access.Getter.IsNil || IsStatic(access.Getter)) throw new InvalidDataException($"{member}: ambiguous property");
                valueType = p.DecodeSignature(source, null).ReturnType;
                writable = !access.Setter.IsNil;
            }
            else if (get.Length == 0 && set.Length == 0 && Value(attrs, Mux + "TypeAttribute", member) == "winrt::IInspectable")
            {
                valueType = "Object";
                writable = false;
            }
            else throw new InvalidDataException($"{member}: missing or ambiguous property type");

            // An attached property can also expose the same identifier through
            // instance accessors. Both surfaces must describe the same value.
            if (target != null && hasValue)
            {
                var instance = md.GetPropertyDefinition(value);
                var access = instance.GetAccessors();
                if (access.Getter.IsNil || IsStatic(access.Getter) || access.Setter.IsNil == writable ||
                    instance.DecodeSignature(source, null).ReturnType != valueType)
                    throw new InvalidDataException($"{member}: attached and instance accessors disagree");
            }
            var legacy = Value(attrs, Mux + "DefaultValueAttribute", member);
            var initial = Value(attrs, Default, member);
            if (legacy != null && initial != null && legacy != initial)
                throw new InvalidDataException($"{member}: conflicting defaults");
            var validation = Value(attrs, Mux + "ValidationCallbackAttribute", member);
            if (validation != null && !Regex.IsMatch(validation, @"^[A-Za-z_]\w*$"))
                throw new InvalidDataException($"{member}: invalid validation callback");
            fields.Add(new Property(name, valueType, writable, target, Value(attrs, Excluded, member) != null,
                initial ?? legacy, validation, identifier, hasValue));
        }
        foreach (var (name, ph) in properties)
        {
            if (Attributes(ph).Any(a => a.Name is Excluded or Default) && !members.Contains(name) &&
                !(name.EndsWith("Property", StringComparison.Ordinal) && members.Contains(name[..^8])))
                throw new InvalidDataException($"{owner}.{name}: authoring attribute on a non-DP");
        }
        return new RuntimeClass(owner, source.Name(type.BaseType), fields, setters);
    }
}
