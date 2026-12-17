// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using System.Collections.Immutable;
using System.Reflection.Metadata;
using System.Reflection.PortableExecutable;

namespace WinUI.CodeGen;

// Read the WinRT declarations as encoded, without CLR type substitutions.
internal sealed class Winmd : ISignatureTypeProvider<string, object?>, IDisposable
{
    private readonly PEReader pe;
    internal MetadataReader Reader { get; }

    internal Winmd(string path)
    {
        pe = new PEReader(File.OpenRead(path), PEStreamOptions.PrefetchMetadata);
        Reader = pe.GetMetadataReader(MetadataReaderOptions.None);
    }

    public void Dispose() => pe.Dispose();
    public string Text(StringHandle name) => Reader.GetString(name);
    public string Hex(BlobHandle blob) => Convert.ToHexString(Reader.GetBlobBytes(blob));

    private string Qualify(StringHandle ns, StringHandle name) =>
        ns.IsNil ? Text(name) : Text(ns) + "." + Text(name);

    public string Name(EntityHandle type) => type.IsNil ? "-" : type.Kind switch
    {
        HandleKind.TypeDefinition => GetTypeFromDefinition(Reader, (TypeDefinitionHandle)type, 0),
        HandleKind.TypeReference => GetTypeFromReference(Reader, (TypeReferenceHandle)type, 0),
        HandleKind.TypeSpecification => GetTypeFromSpecification(Reader, null, (TypeSpecificationHandle)type, 0),
        _ => throw new BadImageFormatException($"Unexpected type handle {type.Kind}")
    };

    public string GetTypeFromDefinition(MetadataReader reader, TypeDefinitionHandle handle, byte rawTypeKind)
    {
        var type = reader.GetTypeDefinition(handle);
        return Qualify(type.Namespace, type.Name);
    }

    public string GetTypeFromReference(MetadataReader reader, TypeReferenceHandle handle, byte rawTypeKind)
    {
        var type = reader.GetTypeReference(handle);
        return Qualify(type.Namespace, type.Name);
    }

    public string GetTypeFromSpecification(MetadataReader reader, object? context, TypeSpecificationHandle handle, byte rawTypeKind) =>
        reader.GetTypeSpecification(handle).DecodeSignature(this, context);

    public string GetPrimitiveType(PrimitiveTypeCode code) => code.ToString();
    public string GetSZArrayType(string element) => element + "[]";
    public string GetByReferenceType(string element) => element + "&";
    public string GetPointerType(string element) => element + "*";
    public string GetGenericInstantiation(string name, ImmutableArray<string> args) => name + "<" + string.Join(",", args) + ">";
    public string GetGenericMethodParameter(object? context, int index) => "!!" + index;
    public string GetGenericTypeParameter(object? context, int index) => "!" + index;
    public string GetModifiedType(string modifier, string element, bool required) =>
        $"{(required ? "modreq" : "modopt")}({modifier}){element}";
    public string GetPinnedType(string element) => "pinned " + element;
    public string GetFunctionPointerType(MethodSignature<string> signature) => "fnptr " + Signature(signature);
    public string GetArrayType(string element, ArrayShape shape) =>
        $"{element}[{shape.Rank}:{string.Join(",", shape.Sizes)}:{string.Join(",", shape.LowerBounds)}]";

    public static string Signature(MethodSignature<string> signature) =>
        $"{signature.Header.RawValue:X2} {signature.GenericParameterCount} {signature.ReturnType}({string.Join(",", signature.ParameterTypes)})";

    public IEnumerable<(string Name, BlobHandle Payload)> Attributes(EntityHandle target)
    {
        foreach (var handle in Reader.GetCustomAttributes(target))
        {
            var attr = Reader.GetCustomAttribute(handle);
            var owner = attr.Constructor.Kind switch
            {
                HandleKind.MemberReference => Reader.GetMemberReference((MemberReferenceHandle)attr.Constructor).Parent,
                HandleKind.MethodDefinition => Reader.GetMethodDefinition((MethodDefinitionHandle)attr.Constructor).GetDeclaringType(),
                _ => throw new BadImageFormatException("Invalid attribute constructor")
            };
            yield return (Name(owner), attr.Value);
        }
    }
}
