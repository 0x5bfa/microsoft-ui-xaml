// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using System.Reflection;
using System.Reflection.Metadata;
using System.Text;

namespace WinUI.CodeGen;

internal sealed partial class Generator
{
    private sealed record XamlDeclaration(string Content, string Item, bool Dictionary, Dictionary<string, string> Getters);
    private readonly Dictionary<string, XamlDeclaration> xamlDeclarations = new(StringComparer.Ordinal);

    private void ReadXamlDeclaration(Winmd source, TypeDefinitionHandle handle)
    {
        var md = source.Reader;
        var type = md.GetTypeDefinition(handle);
        var getters = new Dictionary<string, string>(StringComparer.Ordinal);
        foreach (var ph in type.GetProperties())
        {
            var property = md.GetPropertyDefinition(ph);
            var getter = property.GetAccessors().Getter;
            if (getter.IsNil) continue;
            var flags = md.GetMethodDefinition(getter).Attributes;
            if ((flags & (MethodAttributes.MemberAccessMask | MethodAttributes.Static)) != MethodAttributes.Public) continue;
            getters.Add(source.Text(property.Name), property.DecodeSignature(source, null).ReturnType);
        }

        string content = "";
        foreach (var (name, blob) in source.Attributes(handle))
        {
            if (name != "Microsoft.UI.Xaml.Markup.ContentPropertyAttribute") continue;
            var data = md.GetBlobReader(blob);
            if (data.ReadUInt16() != 1) throw new InvalidDataException(source.Name(handle));
            // MIDL emits Name as a named string field. Older metadata can use
            // the single string constructor instead.
            var named = data;
            if (named.RemainingBytes >= 5 && named.ReadUInt16() == 1 && named.ReadByte() is 0x53 or 0x54 &&
                named.ReadByte() == 0x0e && named.ReadSerializedString() == "Name")
                data = named;
            content = data.ReadSerializedString() ?? "";
        }
        string item = "";
        bool dictionary = false;
        foreach (var ih in type.GetInterfaceImplementations())
        {
            var name = source.Name(md.GetInterfaceImplementation(ih).Interface);
            if (name.StartsWith("Windows.Foundation.Collections.IVector`1<", StringComparison.Ordinal) ||
                name.StartsWith("Windows.Foundation.Collections.IObservableVector`1<", StringComparison.Ordinal))
                item = name[(name.IndexOf('<') + 1)..^1];
            if (name == "Microsoft.UI.Xaml.Interop.IBindableVector") item = "Object";
            if (name == "Windows.Foundation.Collections.IMap`2<Object,Object>") dictionary = true;
        }
        xamlDeclarations.Add(source.Name(handle), new(content, item, dictionary, getters));
    }

    // Private interfaces can add dependency properties without changing the
    // public class declaration. The implementation owns their descriptors.
    private IEnumerable<(string Name, string Type)> AdditionalProperties(Component component, RuntimeClass model)
    {
        if (component.PropertyInterfaces == null) yield break;
        var names = model.Properties.Select(dp => dp.Name).ToHashSet(StringComparer.Ordinal);
        foreach (string contract in component.PropertyInterfaces)
        {
            if (!interfaces.Contains(contract) || !xamlDeclarations.TryGetValue(contract, out var info) || info.Getters.Count == 0)
                throw new InvalidDataException($"Missing property interface {contract} for {model.Name}");
            foreach (var (name, type) in info.Getters.OrderBy(p => p.Key, StringComparer.Ordinal))
            {
                if (!names.Add(name)) throw new InvalidDataException($"Duplicate property {model.Name}.{name}");
                yield return (name, type);
            }
        }
    }

    private void EmitXamlMetadata()
    {
        var types = new SortedDictionary<string, string>(StringComparer.Ordinal);
        void Vector(string type, string cpp)
        {
            if (type.StartsWith("Windows.Foundation.Collections.IVector`1<", StringComparison.Ordinal) ||
                type.StartsWith("Windows.Foundation.Collections.IObservableVector`1<", StringComparison.Ordinal))
            {
                string element = type[(type.IndexOf('<') + 1)..^1];
                types.TryAdd(type, $$"""{ L"{{type}}", L"Object", L"", L"{{element}}", false, nullptr, &append<{{cpp}}> }""");
            }
        }
        var members = new StringBuilder();
        foreach (var component in input.Components.OrderBy(c => c.Name, StringComparer.Ordinal))
        {
            var model = classes[component.Name];
            var declaration = xamlDeclarations[model.Name];
            string owner = model.Name;
            string cpp = model.Namespace + "::" + model.ShortName;
            var methods = Declarations(Path.Combine(input.Templates, Stem(model) + ".h")).ToArray();
            string append = declaration.Item.Length == 0 ? "nullptr" : $"&append<{cpp}>";
            string dictionary = declaration.Dictionary ? "true" : "false";
            string parent = model.Base is "System.Object" or "-" ? "Object" : model.Base;
            types.Add(owner, $$"""{ L"{{owner}}", L"{{parent}}", L"{{declaration.Content}}", L"{{declaration.Item}}", {{dictionary}}, constructor<{{cpp}}>(), {{append}} }""");
            var fields = new HashSet<string>(StringComparer.Ordinal);
            var projected = new HashSet<string>(StringComparer.Ordinal);
            if (!component.Handwritten)
                foreach (var dp in model.Properties)
                {
                    // A static property identifier does not imply that the
                    // declaring class implements DependencyObject.
                    if (parent == "Object" && dp.AttachedTarget == null)
                    {
                        projected.Add(dp.Name);
                        continue;
                    }
                    fields.Add(dp.Name);
                    var getter = methods.FirstOrDefault(m => m.Name == (dp.AttachedTarget == null ? dp.Name : "Get" + dp.Name)
                        && m.ReturnType != "void");
                    if (getter != null) Vector(dp.Type, getter.ReturnType);
                    members.AppendLine($$"""    { L"{{owner}}", L"{{dp.Name}}", L"{{dp.Type}}", &{{model.Implementation}}::{{dp.Name}}Descriptor, nullptr, nullptr },""");
                }
            foreach (var (name, declaredType) in AdditionalProperties(component, model))
            {
                fields.Add(name);
                // The binding view of private observable lists exposes boxed values.
                string type = declaredType.StartsWith("Windows.Foundation.Collections.IObservableVector`1<", StringComparison.Ordinal)
                    ? "Windows.Foundation.Collections.IObservableVector`1<Object>" : declaredType;
                Vector(type, "winrt::Windows::Foundation::Collections::IObservableVector<Object>");
                members.AppendLine($$"""    { L"{{owner}}", L"{{name}}", L"{{type}}", &{{model.Implementation}}::{{name}}Descriptor, nullptr, nullptr },""");
            }
            foreach (var (name, type) in declaration.Getters.OrderBy(kv => kv.Key, StringComparer.Ordinal))
            {
                if (fields.Contains(name) || (!component.Handwritten && !projected.Contains(name) &&
                    component.Implemented?.Contains(name) != true)) continue;
                var getter = methods.FirstOrDefault(m => !m.Static && m.Name == name && m.Parameters.Length == 0);
                if (getter == null || getter.ReturnType == "void" || type.EndsWith("[]", StringComparison.Ordinal)) continue;
                string getterCode = $"[](Object const& owner) {{ return box(owner.as<{cpp}>().{name}()); }}";
                string setter = model.PublicSetters.Contains(name) && methods.Any(m =>
                    !m.Static && m.Name == name && m.ReturnType == "void" && m.Parameters.Length > 0)
                    ? $"[](Object const& owner, Object const& value) {{ owner.as<{cpp}>().{name}(read<{getter.ReturnType}>(value)); }}"
                    : "nullptr";
                members.AppendLine($$"""    { L"{{owner}}", L"{{name}}", L"{{type}}", nullptr, {{getterCode}}, {{setter}} },""");
                Vector(type, getter.ReturnType);
            }
        }
        var enumHeaders = enumMembers.Keys.Select(name => name[..name.LastIndexOf('.')])
            .Distinct(StringComparer.Ordinal).Order(StringComparer.Ordinal)
            .Select(ns => $"#include <winrt/{ns}.h>{Environment.NewLine}");
        files.Add("WinUI.enumTypes.g.h", string.Concat(enumHeaders));
        var values = new StringBuilder();
        foreach (var (name, constants) in enumMembers)
            foreach (var (constant, value) in constants)
                values.AppendLine($$"""    { L"{{name}}", L"{{constant}}", {{value}}u, &box_enum<winrt::{{name.Replace(".", "::")}}> },""");
        var platform = new StringBuilder();
        foreach (var (name, flags) in sdkEnums)
            platform.AppendLine($$"""    { L"{{name}}", {{(flags ? "true" : "false")}}, &box_enum<winrt::{{name.Replace(".", "::")}}> },""");
        files.Add("WinUI.metadata.g.inl", $$"""
            static constexpr ClassInfo classes[] = {
            {{string.Concat(types.Values.Select(line => "    " + line + "," + Environment.NewLine))}}};
            static constexpr MemberInfo members[] = {
            {{members}}};
            static constexpr EnumValue constants[] = {
            {{values}}    { {}, {}, 0, nullptr }
            };
            static constexpr PlatformEnum platformEnums[] = {
            {{platform}}    { {}, false, nullptr }
            };
            """);
    }
}
