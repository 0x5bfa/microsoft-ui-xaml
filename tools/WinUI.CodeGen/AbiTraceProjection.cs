// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

using System.Reflection;
using System.Text.RegularExpressions;

namespace WinUI.CodeGen;

internal sealed partial class Generator
{
    private sealed record ApiTrace(string Name, string Owner, bool Static);

    private static readonly Regex Producer = new(
        @"^    struct produce<D, winrt::(?<name>[\w:]+)>[^\n]*\n    \{\n.*?^    \};",
        RegexOptions.Multiline | RegexOptions.Singleline);

    // This is the producer emitted by the pinned C++/WinRT tool. Keep its
    // marshaling and exception conversion intact when instrumenting the ABI.
    private static readonly Regex AbiMethod = new(
        @"^(?<signature>        std::int32_t __stdcall (?<name>\w+)\([^\n]*\) noexcept final)(?<try> try)?\n" +
        @"        \{\n(?<body>.*?)^        \}\n(?<catch>        catch \(\.\.\.\) \{ return to_hresult\(\); \}\n)?",
        RegexOptions.Multiline | RegexOptions.Singleline);

    internal static void WriteAbiTraceProjection(string projectionDirectory, string indexDirectory,
        string outputDirectory, string[] inputs)
    {
        var index = ReadTable(indexDirectory, "EtwMethod");
        var methods = new Dictionary<string, string[]>(StringComparer.Ordinal);
        var owners = new List<(string Owner, string Interface, bool Static)>();
        foreach (var file in inputs)
        {
            using var metadata = new Winmd(file);
            foreach (var handle in metadata.Reader.TypeDefinitions)
            {
                var type = metadata.Reader.GetTypeDefinition(handle);
                var name = metadata.Name(handle);
                if (!name.StartsWith("Microsoft.UI.Xaml.", StringComparison.Ordinal)) continue;
                if (type.Attributes.HasFlag(TypeAttributes.Interface))
                {
                    methods.Add(name, type.GetMethods().Select(m =>
                        metadata.Text(metadata.Reader.GetMethodDefinition(m).Name)).ToArray());
                    continue;
                }
                foreach (var implementation in type.GetInterfaceImplementations())
                    owners.Add((name, metadata.Name(metadata.Reader.GetInterfaceImplementation(implementation).Interface), false));
                foreach (var (attribute, payload) in metadata.Attributes(handle))
                {
                    if (attribute != "Windows.Foundation.Metadata.StaticAttribute") continue;
                    var data = metadata.Reader.GetBlobReader(payload);
                    if (data.ReadUInt16() != 1 || data.ReadSerializedString() is not string staticInterface)
                        throw new BadImageFormatException($"Invalid static interface for {name}");
                    owners.Add((name, staticInterface.Split(',')[0], true));
                }
            }
        }

        var shared = owners.GroupBy(owner => owner.Interface.Replace(".", "::"), StringComparer.Ordinal)
            .Where(group => group.Select(owner => owner.Owner).Distinct(StringComparer.Ordinal).Skip(1).Any())
            .Select(group => group.Key).ToHashSet(StringComparer.Ordinal);
        var traces = new Dictionary<string, Dictionary<string, HashSet<ApiTrace>>>(StringComparer.Ordinal);
        foreach (var (owner, @interface, isStatic) in owners)
        {
            if (!methods.TryGetValue(@interface, out var interfaceMethods)) continue;
            foreach (var method in interfaceMethods)
            {
                var stableName = $"{owner[(owner.LastIndexOf('.') + 1)..]}_{method}";
                // XamlGen used the implementation name for some Application statics.
                if (owner == "Microsoft.UI.Xaml.Application" && !index.ContainsKey(stableName))
                    stableName = $"FrameworkApplication_{method}";
                if (!index.ContainsKey(stableName)) continue;
                if (!traces.TryGetValue(@interface.Replace(".", "::"), out var interfaceTraces))
                    traces.Add(@interface.Replace(".", "::"), interfaceTraces = new(StringComparer.Ordinal));
                if (!interfaceTraces.TryGetValue(method, out var candidates))
                    interfaceTraces.Add(method, candidates = []);
                candidates.Add(new ApiTrace(stableName, owner, isStatic));
            }
        }

        string output = Path.Combine(outputDirectory, "winrt");
        string source = Path.Combine(projectionDirectory, "winrt");
        Directory.CreateDirectory(output);
        var emitted = new SortedSet<string>(StringComparer.Ordinal);
        var matched = new HashSet<(string Interface, string Method)>();
        foreach (var header in Directory.EnumerateFiles(source, "Microsoft.UI.Xaml*.h"))
        {
            var declarations = new SortedSet<string>(StringComparer.Ordinal);
            string original = File.ReadAllText(header).ReplaceLineEndings("\n");
            string rewritten = Producer.Replace(original, producer =>
            {
                string name = producer.Groups["name"].Value;
                if (!traces.TryGetValue(name, out var interfaceTraces)) return producer.Value;
                return AbiMethod.Replace(producer.Value, abi =>
                {
                    string method = abi.Groups["name"].Value;
                    if (!interfaceTraces.TryGetValue(method, out var trace)) return abi.Value;
                    if (!matched.Add((name, method)) || abi.Groups["try"].Success != abi.Groups["catch"].Success)
                        throw new InvalidDataException($"Unexpected C++/WinRT producer for {name}.{method}");
                    return TraceAbiMethod(abi, trace.OrderBy(item => item.Owner, StringComparer.Ordinal).ToArray(),
                        shared.Contains(name), declarations);
                });
            });
            if (rewritten == original) continue;
            string name = Path.GetFileName(header);
            emitted.Add(name);
            rewritten = rewritten.Replace("#pragma once\n", "#pragma once\n#include \"core/diagnostics/XamlApiTrace.h\"\n" +
                string.Concat(declarations), StringComparison.Ordinal);
            string path = Path.Combine(output, name);
            if (!File.Exists(path) || File.ReadAllText(path) != rewritten)
                File.WriteAllText(path, rewritten);
        }
        var missing = traces.SelectMany(i => i.Value.Keys.Select(m => (Interface: i.Key, Method: m)))
            .Where(method => !matched.Contains(method)).ToArray();
        if (missing.Length != 0 || matched.Count == 0)
            throw new InvalidDataException($"Missing C++/WinRT producers for ETW: {string.Join(", ", missing.Take(12))}");
        string stamp = Path.Combine(outputDirectory, "outputs.txt");
        if (File.Exists(stamp))
            foreach (string name in File.ReadLines(stamp))
                if (name == Path.GetFileName(name) && !emitted.Contains(name))
                    File.Delete(Path.Combine(output, name));
        File.WriteAllLines(stamp, emitted);
        Console.WriteLine($"Instrumented {matched.Count} XAML ABI methods across {emitted.Count} projection headers.");
    }

    private static string TraceAbiMethod(Match abi, ApiTrace[] traces, bool shared, ISet<string> declarations)
    {
        string body = abi.Groups["body"].Value;
        var first = traces[0];
        if (traces.Any(trace => trace.Static != first.Static) || (shared && first.Static))
            throw new InvalidDataException($"Ambiguous static ETW interface for {first.Name}");
        string objectAddress = first.Static ? "nullptr" : "&this->shim()";
        string begin = "";
        string method = $"\"{first.Name}\"";
        if (shared)
        {
            var dispatch = new System.Text.StringBuilder("            constexpr auto method = []() -> char const*\n            {\n");
            foreach (var trace in traces)
            {
                int split = trace.Owner.LastIndexOf('.');
                string scopeName = "winrt::" + trace.Owner[..split].Replace(".", "::") + "::implementation";
                string component = trace.Owner[(split + 1)..];
                declarations.Add($"namespace {scopeName} {{ struct {component}; }}\n");
                dispatch.AppendLine($"                if constexpr (std::is_same_v<D, {scopeName}::{component}>) return \"{trace.Name}\";");
            }
            dispatch.AppendLine("                return nullptr;").AppendLine("            }();");
            begin = dispatch.ToString();
            method = "method";
        }
        string scope = begin + $"            ::mux::runtime::XamlApiTrace trace({objectAddress}, {method});\n";
        string signature = abi.Groups["signature"].Value;
        if (!abi.Groups["try"].Success) return signature + "\n        {\n" + scope + body + "        }\n";
        string indentedBody = Regex.Replace(body, @"^ +", match => match.Value + "    ", RegexOptions.Multiline);
        return $$"""
            {{signature}}
                    {
            {{scope}}            try
                        {
            {{indentedBody}}            }
                        catch (...)
                        {
                            return trace.finish(to_hresult());
                        }
                    }

            """;
    }
}
