// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Reflection;
using System.Reflection.Metadata;
using System.Xml.Linq;

namespace WinUI.CodeGen;

internal static class Registrations
{
    internal static readonly XNamespace Appx = "http://schemas.microsoft.com/appx/manifest/foundation/windows10";
    internal const string InProcess = "windows.activatableClass.inProcessServer";

    internal static XElement Class(string name, string threading) =>
        new(Appx + "ActivatableClass", new XAttribute("ActivatableClassId", name), new XAttribute("ThreadingModel", threading));

    internal static XElement Extension(string dll, IEnumerable<XElement> classes) =>
        new(Appx + "Extension", new XAttribute("Category", InProcess),
            new XElement(Appx + "InProcessServer", new XElement(Appx + "Path", dll), classes));

    internal static void WriteMerged(string output, string product, string platform, string[] inputs)
    {
        var sources = inputs.Chunk(2).Select(pair => (Path: pair[0], Dll: pair[1])).ToArray();
        var factories = new HashSet<string>(StringComparer.Ordinal);
        foreach (var (path, _) in sources)
        {
            using var metadata = new Winmd(path);
            foreach (var handle in metadata.Reader.TypeDefinitions)
            {
                var type = metadata.Reader.GetTypeDefinition(handle);
                if ((type.Attributes & TypeAttributes.Interface) == 0 ||
                    !metadata.Text(type.Name).EndsWith("Factory", StringComparison.Ordinal)) continue;
                string name = metadata.Name(handle);
                if (name == "Microsoft.UI.Xaml.Media.Animation.ITransitionFactory" ||
                    type.GetMethods().Any(method => metadata.Text(metadata.Reader.GetMethodDefinition(method).Name)
                        .StartsWith("CreateInstance", StringComparison.Ordinal)))
                    factories.Add(name);
            }
        }

        var servers = new SortedDictionary<string, SortedDictionary<string, string>>(StringComparer.OrdinalIgnoreCase);
        var registrations = new Dictionary<string, (string Dll, string Threading)>(StringComparer.Ordinal);

        void Register(string dll, string name, string threading)
        {
            if (registrations.TryGetValue(name, out var previous))
            {
                if (previous != (dll, threading)) throw new InvalidDataException($"Conflicting registration for {name}");
                return;
            }
            if (!servers.TryGetValue(dll, out var names))
                servers.Add(dll, names = new(StringComparer.Ordinal));
            else if (servers.Keys.First(key => StringComparer.OrdinalIgnoreCase.Equals(key, dll)) != dll)
                throw new InvalidDataException($"Inconsistent server name casing for {dll}");
            names.Add(name, threading);
            registrations.Add(name, (dll, threading));
        }

        foreach (string input in new[] { product, platform }.Where(path => path != "-"))
        {
            var document = XDocument.Load(input);
            foreach (var server in document.Descendants(Appx + "InProcessServer"))
            {
                string dll = (string?)server.Element(Appx + "Path") ??
                    throw new InvalidDataException($"Missing implementation DLL in {input}");
                foreach (var type in server.Elements(Appx + "ActivatableClass"))
                    Register(dll, (string?)type.Attribute("ActivatableClassId") ??
                        throw new InvalidDataException($"Missing class name in {input}"),
                        (string?)type.Attribute("ThreadingModel") ??
                        throw new InvalidDataException($"Missing threading model in {input}"));
            }
        }

        foreach (var (path, dll) in sources)
        {
            using var metadata = new Winmd(path);
            foreach (var handle in metadata.Reader.TypeDefinitions)
            {
                var type = metadata.Reader.GetTypeDefinition(handle);
                if ((type.Attributes & TypeAttributes.VisibilityMask) != TypeAttributes.Public) continue;
                if (metadata.Attributes(handle).Any(attribute => attribute.Name switch
                    {
                        "Windows.Foundation.Metadata.ActivatableAttribute" or "Windows.Foundation.Metadata.StaticAttribute" => true,
                        "Windows.Foundation.Metadata.ComposableAttribute" => HasFactory(metadata, attribute.Payload, factories),
                        _ => false
                    }))
                    Register(dll, metadata.Name(handle), "both");
            }
        }

        Directory.CreateDirectory(output);
        var entries = servers.Select(server => Extension(server.Key,
            server.Value.Select(type => Class(type.Key, type.Value)))).ToArray();
        new XElement(Appx + "Data", entries).Save(Path.Combine(output, "LiftedWinRTClassRegistrations.xml"));
        // AppX packaging consumers insert this fragment inside their own Extensions element.
        File.WriteAllLines(Path.Combine(output, "TestExtensions.xml"),
            entries.Select(entry => entry.ToString().Replace($" xmlns=\"{Appx}\"", "")));
    }

    private static bool HasFactory(Winmd metadata, BlobHandle attribute, HashSet<string> factories)
    {
        var data = metadata.Reader.GetBlobReader(attribute);
        if (data.ReadUInt16() != 1) throw new BadImageFormatException("Invalid composable attribute prolog");
        return data.ReadSerializedString() is { } type && factories.Contains(type.Split(',')[0]);
    }
}

internal sealed partial class Generator
{
    private void WriteRegistrations(SortedSet<string> factories)
    {
        const string core = "Microsoft.UI.Xaml.dll";
        XNamespace assembly = "urn:schemas-microsoft-com:asm.v1";
        XNamespace winrt = "urn:schemas-microsoft-com:winrt.v1";
        XElement FileEntry(string dll, IEnumerable<string> names) =>
            new(assembly + "file", new XAttribute("name", dll),
                names.Select(name => new XElement(winrt + "activatableClass",
                    new XAttribute("name", name), new XAttribute("threadingModel", "both"))));
        XElement Manifest(IEnumerable<XElement> entries) =>
            new(assembly + "assembly", new XAttribute("manifestVersion", "1.0"), entries);

        // The isolated test client probes only the DLL produced by this build.
        files.Add("WinUI.manifest", Manifest([FileEntry("WinUI.Candidate.dll", factories)]).ToString());
        var servers = new SortedDictionary<string, SortedSet<string>>(StringComparer.OrdinalIgnoreCase)
        {
            [core] = factories
        };
        var registered = new HashSet<string>(factories, StringComparer.Ordinal);
        foreach (string path in input.ExternalServers ?? [])
        {
            using var external = new Winmd(path);
            string dll = Path.GetFileNameWithoutExtension(path) + ".dll";
            var names = new SortedSet<string>(StringComparer.Ordinal);
            foreach (var type in external.Reader.TypeDefinitions)
            {
                if (!external.Attributes(type).Any(a => a.Name is
                    "Windows.Foundation.Metadata.ActivatableAttribute" or
                    "Windows.Foundation.Metadata.StaticAttribute" or
                    "Windows.Foundation.Metadata.ComposableAttribute")) continue;
                string name = external.Name(type);
                if (!registered.Add(name)) throw new InvalidDataException($"Duplicate registration for {name}");
                names.Add(name);
            }
            if (names.Count == 0) throw new InvalidDataException($"No activatable classes in {path}");
            servers.Add(dll, names);
        }

        // Both packaged and registration-free consumers must use the same server for a class.
        files.Add("Microsoft.UI.Xaml.manifest", Manifest(servers.Select(s => FileEntry(s.Key, s.Value))).ToString());
        var extensions = new XElement(Registrations.Appx + "Data");
        var items = new XElement("ItemGroup");
        foreach (var (dll, names) in servers)
        {
            foreach (var name in names)
            {
                items.Add(new XElement("WinUIRuntimeClass", new XAttribute("Include", name),
                    new XAttribute("ImplementationDll", dll), new XAttribute("ThreadingModel", "both")));
            }
            extensions.Add(Registrations.Extension(dll, names.Select(name => Registrations.Class(name, "both"))));
        }
        files.Add("Microsoft.UI.Xaml.registrations.xml", extensions.ToString());
        files.Add("Microsoft.UI.Xaml.props", new XElement("Project", items).ToString());
    }
}
