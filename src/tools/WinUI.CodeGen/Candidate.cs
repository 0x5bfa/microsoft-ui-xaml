// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Text.Json;

namespace WinUI.CodeGen;

internal static class Candidate
{
    internal static void Prepare(string source, string build, bool preview)
    {
        const string prefix = "Microsoft.UI.Xaml";
        string metadata = Path.Combine(build, "metadata");
        string output = Directory.CreateDirectory(Path.Combine(build, "candidate")).FullName;
        var types = new Dictionary<string, string>(StringComparer.Ordinal);
        void Include(string file)
        {
            string manifest = Path.Combine(source, "src", "projection", file);
            using var document = JsonDocument.Parse(File.ReadAllText(manifest));
            foreach (var entry in document.RootElement.EnumerateObject())
                if (entry.Value.GetString() is not string methods || !types.TryAdd(entry.Name, methods))
                    throw new InvalidDataException($"Invalid or duplicate component {entry.Name} in {file}");
        }
        Include("Components.json");
        if (preview) Include("Components.Preview.json");
        var directory = Path.Combine(source, "src", "projection", "components");
        if (Directory.Exists(directory))
        {
            foreach (string file in Directory.EnumerateFiles(directory, "*.json").Order(StringComparer.Ordinal))
            {
                if (preview || !file.EndsWith(".Preview.json", StringComparison.OrdinalIgnoreCase))
                    Include(file);
            }
        }
        var components = types.Select(entry =>
        {
            string name = entry.Key;
            bool privateControl = name.StartsWith("Microsoft.UI.Private.Controls.", StringComparison.Ordinal);
            bool isPrivate = privateControl || name.StartsWith("Microsoft.UI.Private.Media.", StringComparison.Ordinal);
            string folder = privateControl || name.StartsWith("Controls.", StringComparison.Ordinal) ? "controls" : "runtime";
            string leaf = name.Split('.')[^1];
            string header = $"{folder}/{leaf}/{leaf}.mux.h";
            if (entry.Value is "@auto" or "@auto @fields") header = $"{name}.mux.g.h";
            else if (!File.Exists(Path.Combine(source, "src", header))) throw new FileNotFoundException(header);
            return new Component(isPrivate ? name : $"{prefix}.{name}", header, entry.Value == "*",
                entry.Value.Split(' ', StringSplitOptions.RemoveEmptyEntries));
        }).ToArray();
        var pairs = new[] { "controls.controls", "coretypes" }.Select(name =>
        {
            string file = $"microsoft.ui.xaml.{name}.winmd";
            return new MetadataPair(Path.Combine(metadata, "source", file), Path.Combine(metadata, "authoring", file));
        }).ToArray();
        var contracts = new List<string>
        {
            Path.Combine(metadata, "core", "Microsoft.UI.Xaml.winmd"),
            Path.Combine(metadata, "Microsoft.UI.Xaml.Controls.g.winmd")
        };
        if (preview) contracts.Add(Path.Combine(metadata, "Microsoft.UI.Xaml.Controls.Tabular.g.winmd"));
        var settings = new GenerationInput(contracts.ToArray(),
            pairs, Path.Combine(source, @"src\projection\indexes"), Path.Combine(output, "stubs"),
            prefix, components, Path.Combine(output, "mux"), AllowIncompleteSurface: true);
        File.WriteAllText(Path.Combine(output, "config.json"), JsonSerializer.Serialize(settings));
    }
}
