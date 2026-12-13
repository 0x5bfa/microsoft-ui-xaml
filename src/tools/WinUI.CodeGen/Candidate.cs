// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Text.Json;

namespace WinUI.CodeGen;

internal static class Candidate
{
    internal static void Prepare(string source, string build)
    {
        const string prefix = "Microsoft.UI.Xaml";
        string metadata = Path.Combine(build, "metadata");
        string output = Directory.CreateDirectory(Path.Combine(build, "candidate")).FullName;
        string manifest = Path.Combine(source, "src", "tests", "runtime", "Candidate.json");
        var types = JsonSerializer.Deserialize<Dictionary<string, string>>(File.ReadAllText(manifest))
            ?? throw new InvalidDataException(manifest);
        var components = types.Select(entry =>
        {
            string name = entry.Key;
            string folder = name.StartsWith("Controls.", StringComparison.Ordinal) ? "controls" : "runtime";
            string leaf = name.Split('.')[^1];
            string header = $"{folder}/{leaf}/{leaf}.mux.h";
            if (!File.Exists(Path.Combine(source, "src", header))) throw new FileNotFoundException(header);
            return new Component($"{prefix}.{name}", header, entry.Value == "*",
                entry.Value.Split(' ', StringSplitOptions.RemoveEmptyEntries));
        }).ToArray();
        var pairs = new[] { "controls.controls", "coretypes" }.Select(name =>
        {
            string file = $"microsoft.ui.xaml.{name}.winmd";
            return new MetadataPair(Path.Combine(metadata, "source", file), Path.Combine(metadata, "authoring", file));
        }).ToArray();
        var settings = new GenerationInput(
            [Path.Combine(metadata, "core", "Microsoft.UI.Xaml.winmd"), Path.Combine(metadata, "Microsoft.UI.Xaml.Controls.g.winmd")],
            pairs, Path.Combine(source, @"dxaml\xcp\tools\XCPTypesAutoGen\XamlGen"), Path.Combine(output, "stubs"),
            prefix, components, Path.Combine(output, "mux"), AllowIncompleteSurface: true);
        File.WriteAllText(Path.Combine(output, "config.json"), JsonSerializer.Serialize(settings));
        File.WriteAllLines(Path.Combine(output, "types.txt"), components.Select(c => c.Name));
    }
}
