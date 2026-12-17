// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using System.Reflection;
using System.Reflection.Metadata;

namespace WinUI.CodeGen;

internal static class Contract
{
    // Metadata tokens depend on the input merge order. Use resolved names for
    // references, but keep interface slots, field layout and parameter order.
    internal static IEnumerable<string> Describe(Winmd source, params string[] omittedAttributes)
    {
        var md = source.Reader;
        string Attributes(EntityHandle h) => string.Concat(source.Attributes(h)
            .Where(a => !omittedAttributes.Contains(a.Name, StringComparer.Ordinal))
            .Select(a => $" [{a.Name}={source.Hex(a.Payload)}]").Order(StringComparer.Ordinal));

        string ConstantValue(ConstantHandle h)
        {
            if (h.IsNil) return "";
            var value = md.GetConstant(h);
            return $" ={value.TypeCode}:{source.Hex(value.Value)}";
        }

        string MethodName(MethodDefinitionHandle h) => h.IsNil ? "-" : source.Text(md.GetMethodDefinition(h).Name);

        foreach (var handle in md.TypeDefinitions.OrderBy(h => source.Name(h), StringComparer.Ordinal))
        {
            var type = md.GetTypeDefinition(handle);
            if (source.Text(type.Name) == "<Module>" || omittedAttributes.Contains(source.Name(handle), StringComparer.Ordinal)) continue;
            string owner = source.Name(handle);
            var layout = type.GetLayout();
            yield return $"{owner} type {type.Attributes:X} {source.Name(type.BaseType)} {layout.PackingSize}:{layout.Size}{Attributes(handle)}";
            foreach (var h in type.GetInterfaceImplementations())
            {
                var implemented = md.GetInterfaceImplementation(h);
                yield return $"{owner} implements {source.Name(implemented.Interface)}{Attributes(h)}";
            }
            foreach (var h in type.GetFields())
            {
                var field = md.GetFieldDefinition(h);
                yield return $"{owner} field {source.Text(field.Name)} {field.Attributes:X} {field.GetOffset()} {field.DecodeSignature(source, null)}{ConstantValue(field.GetDefaultValue())}{Attributes(h)}";
            }
            int slot = 0;
            foreach (var h in type.GetMethods())
            {
                var method = md.GetMethodDefinition(h);
                string position = type.Attributes.HasFlag(TypeAttributes.Interface) ? $" slot={slot++}" : "";
                string name = MethodName(h);
                string signature = Winmd.Signature(method.DecodeSignature(source, null));
                yield return $"{owner} method {name}{position} {method.Attributes:X} {signature}{Attributes(h)}";
                foreach (var p in method.GetParameters())
                {
                    var param = md.GetParameter(p);
                    yield return $"{owner} param {name} {param.SequenceNumber} {param.Attributes:X} {source.Text(param.Name)}{ConstantValue(param.GetDefaultValue())}{Attributes(p)}";
                }
            }
            foreach (var h in type.GetProperties())
            {
                var prop = md.GetPropertyDefinition(h);
                var access = prop.GetAccessors();
                yield return $"{owner} property {source.Text(prop.Name)} {prop.Attributes:X} {Winmd.Signature(prop.DecodeSignature(source, null))} {MethodName(access.Getter)} {MethodName(access.Setter)}{Attributes(h)}";
            }
            foreach (var h in type.GetEvents())
            {
                var evt = md.GetEventDefinition(h);
                var access = evt.GetAccessors();
                yield return $"{owner} event {source.Text(evt.Name)} {evt.Attributes:X} {source.Name(evt.Type)} {MethodName(access.Adder)} {MethodName(access.Remover)}{Attributes(h)}";
            }
        }
    }
}
