// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Text.Json;

namespace WinUI.CodeGen;

internal static class Candidate
{
    // A class can exist in both channels while some of its members are
    // declared only in Preview. Keep the implementation list in one place.
    internal static string[] Methods(string value, bool preview)
    {
        var names = value.Split(' ', StringSplitOptions.RemoveEmptyEntries);
        int marker = Array.IndexOf(names, "@preview");
        if (marker < 0) return names;
        if (marker == names.Length - 1 || names.Any(name => name != "@preview" && (name == "*" || name.StartsWith('@'))) ||
            Array.LastIndexOf(names, "@preview") != marker)
            throw new InvalidDataException($"Invalid channel-specific method list '{value}'");
        return preview ? [.. names[..marker], .. names[(marker + 1)..]] : names[..marker];
    }

    internal static void Prepare(string source, string build, bool preview, string sdkMetadata, string[] externalServers)
    {
        const string prefix = "Microsoft.UI.Xaml";
        string metadata = Path.Combine(build, "metadata");
        string output = Directory.CreateDirectory(Path.Combine(build, "candidate")).FullName;
        var types = new Dictionary<string, string>(StringComparer.Ordinal);
        var propertyInterfaces = new Dictionary<string, string[]>(StringComparer.Ordinal);
        void Include(string file)
        {
            string manifest = Path.Combine(source, "eng", "projection", file);
            using var document = JsonDocument.Parse(File.ReadAllText(manifest));
            if (file.EndsWith(".properties.json", StringComparison.OrdinalIgnoreCase))
            {
                foreach (var entry in document.RootElement.EnumerateObject())
                {
                    var names = entry.Value.EnumerateArray().Select(value => $"{prefix}.{value.GetString()}").ToArray();
                    if (names.Length == 0 || !propertyInterfaces.TryAdd(entry.Name, names))
                        throw new InvalidDataException($"Invalid or duplicate property interfaces for {entry.Name}");
                }
                return;
            }
            foreach (var entry in document.RootElement.EnumerateObject())
                if (entry.Value.GetString() is not string methods || !types.TryAdd(entry.Name, methods))
                    throw new InvalidDataException($"Invalid or duplicate component {entry.Name} in {file}");
        }
        Include("Components.json");
        if (preview) Include("Components.Preview.json");
        var directory = Path.Combine(source, "eng", "projection", "components");
        if (Directory.Exists(directory))
        {
            foreach (string file in Directory.EnumerateFiles(directory, "*.json").Order(StringComparer.Ordinal))
            {
                if (preview || !file.EndsWith(".Preview.json", StringComparison.OrdinalIgnoreCase))
                    Include(file);
            }
        }
        foreach (var name in propertyInterfaces.Keys)
            if (!types.ContainsKey(name)) throw new InvalidDataException($"Unknown property owner {name}");
        string sourceDirectory = Path.Combine(source, "src");
        var runtimeDirectories = Directory.EnumerateDirectories(sourceDirectory)
            .Where(directory => Path.GetFileName(directory) is not ("core" or "resources" or "thirdparty"))
            .ToArray();
        var implementationHeaders = runtimeDirectories
            .SelectMany(directory => Directory.EnumerateFiles(directory, "*.h", SearchOption.AllDirectories))
            .ToLookup(Path.GetFileName, StringComparer.OrdinalIgnoreCase);
        var factorySources = runtimeDirectories
            .SelectMany(directory => Directory.EnumerateFiles(directory, "*.cpp", SearchOption.AllDirectories))
            .Where(file => File.ReadLines(file).Any(line => line.StartsWith("#include \"", StringComparison.Ordinal) &&
                line.EndsWith(".factory.g.inl\"", StringComparison.Ordinal)))
            .Order(StringComparer.Ordinal).ToArray();
        var factorySourceByType = factorySources.ToDictionary(file => Path.GetFileNameWithoutExtension(file)!, StringComparer.OrdinalIgnoreCase);
        File.WriteAllLines(Path.Combine(output, "factory.sources"), factorySources);
        var components = types.Select(entry =>
        {
            string name = entry.Key;
            bool privateControl = name.StartsWith("Microsoft.UI.Private.Controls.", StringComparison.Ordinal);
            bool isPrivate = privateControl || name.StartsWith("Microsoft.UI.Private.Media.", StringComparison.Ordinal);
            string shortName = name.Split('.')[^1];
            var headers = implementationHeaders[$"{shortName}.h"].ToArray();
            if (headers.Length == 0)
                throw new FileNotFoundException($"Runtime implementation header for {name}");
            if (headers.Length != 1)
                throw new InvalidDataException($"Multiple runtime implementation headers for {name}: {string.Join(", ", headers)}");
            string header = Path.GetRelativePath(sourceDirectory, headers[0]).Replace('\\', '/');
            string? factorySource = factorySourceByType.TryGetValue(shortName, out var factoryFile)
                ? Path.GetRelativePath(sourceDirectory, factoryFile).Replace('\\', '/') : null;
            return new Component(isPrivate ? name : $"{prefix}.{name}", header, entry.Value == "*",
                Methods(entry.Value, preview), propertyInterfaces.GetValueOrDefault(name), factorySource);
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
        contracts.Add(Path.Combine(metadata, "private", "microsoft.ui.xaml.private.winmd"));
        var settings = new GenerationInput(contracts.ToArray(),
            pairs, Path.Combine(source, @"eng\projection\indexes"), Path.Combine(output, "stubs"),
            prefix, components, Path.Combine(output, "mux"), ExternalServers: externalServers, SdkMetadata: sdkMetadata);
        File.WriteAllText(Path.Combine(output, "config.json"), JsonSerializer.Serialize(settings));
    }
}
