// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Xml.Linq;

namespace WinUI.CodeGen;

internal sealed partial class Generator
{
    private void WriteRegistrations(SortedSet<string> factories)
    {
        const string core = "Microsoft.UI.Xaml.dll";
        XNamespace assembly = "urn:schemas-microsoft-com:asm.v1";
        XNamespace winrt = "urn:schemas-microsoft-com:winrt.v1";
        XNamespace appx = "http://schemas.microsoft.com/appx/manifest/foundation/windows10";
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
        var extensions = new XElement(appx + "Data");
        var items = new XElement("ItemGroup");
        foreach (var (dll, names) in servers)
        {
            var server = new XElement(appx + "InProcessServer", new XElement(appx + "Path", dll));
            foreach (var name in names)
            {
                server.Add(new XElement(appx + "ActivatableClass",
                    new XAttribute("ActivatableClassId", name), new XAttribute("ThreadingModel", "both")));
                items.Add(new XElement("WinUIRuntimeClass", new XAttribute("Include", name),
                    new XAttribute("ImplementationDll", dll), new XAttribute("ThreadingModel", "both")));
            }
            extensions.Add(new XElement(appx + "Extension",
                new XAttribute("Category", "windows.activatableClass.inProcessServer"), server));
        }
        files.Add("Microsoft.UI.Xaml.registrations.xml", extensions.ToString());
        files.Add("Microsoft.UI.Xaml.props", new XElement("Project", items).ToString());
    }
}
