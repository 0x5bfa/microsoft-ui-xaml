// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Security.Cryptography;
using System.Text.Json;
using System.Xml.Linq;

namespace WinUI.CodeGen;

internal static class XamlInputs
{
    internal static void Write(string project, string directory, string sdk, string version, string tools)
    {
        var name = Path.GetFileNameWithoutExtension(project);
        string output = Path.Combine(directory, "generated") + Path.DirectorySeparatorChar;
        string local = Path.Combine(directory, name + ".winmd");
        object Item(string path) => new
        {
            ItemSpec = path, FullPath = path, IsSystemReference = path.StartsWith(sdk, StringComparison.OrdinalIgnoreCase)
        };
        var references = File.ReadAllLines(Path.Combine(directory, "references.txt"));
        var pages = File.ReadAllLines(Path.Combine(directory, "pages.txt"));
        var headers = Directory.EnumerateFiles(Path.GetDirectoryName(project)!, "*.h").Select(Item).ToArray();
        var contracts = Directory.EnumerateFiles(Path.Combine(sdk, "References", version), "*.winmd", SearchOption.AllDirectories);
        foreach (var pass in new[] { 1, 2 })
        {
            var settings = new
            {
                ProjectPath = project, ProjectName = name, RootNamespace = name,
                Language = "CppWinRT", LanguageSourceExtension = ".cpp", OutputPath = output,
                OutputType = "winmdobj", BuildConfiguration = "Release", XamlPlatform = "UWP",
                ReferenceAssemblyPaths = new[] {
                    Item(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows), @"Microsoft.NET\Framework64\v4.0.30319")),
                    Item(Path.GetDirectoryName(references[0])!)
                },
                ReferenceAssemblies = references.Concat(contracts).Select(Item),
                XamlApplications = Array.Empty<object>(), XamlPages = pages.Select(Item),
                TargetPlatformMinVersion = "10.0.19041.0", IsPass1 = pass == 1, WindowsSdkPath = sdk + "\\",
                SavedStateFile = Path.Combine(output, "save.xml"), GenXbfPath = tools + "\\",
                PrecompiledHeaderFile = "pch.h", XAMLFingerprint = false, UseVCMetaManaged = false,
                LocalAssembly = pass == 2 && File.Exists(local) ? new[] { Item(local) } : null,
                FeatureControlFlags = "", CodeGenerationControlFlags = "", ClIncludeFiles = headers,
                CIncludeDirectories = Path.GetDirectoryName(project), TargetFileName = name + ".dll"
            };
            File.WriteAllText(Path.Combine(directory, $"in{pass}.json"), JsonSerializer.Serialize(settings));
        }
    }

    internal static void Manifest(string snapshot, string revision, string channel, string output)
    {
        using var package = JsonDocument.Parse(File.ReadAllText(Path.Combine(snapshot, "product.json")));
        var root = package.RootElement;
        if (root.GetProperty("Revision").GetString() != revision || root.GetProperty("Channel").GetString() != channel ||
            root.GetProperty("Machine").GetString() != "Amd64")
            throw new InvalidDataException("The reference revision, channel or architecture does not match.");
        foreach (string section in new[] { "Inputs", "Files" })
        {
            foreach (var file in root.GetProperty(section).EnumerateArray())
            {
                string name = file.GetProperty("Path").GetString()!;
                if (name != "test-registrations.xml" && !name.EndsWith(".winmd", StringComparison.OrdinalIgnoreCase)) continue;
                using var stream = File.OpenRead(Path.Combine(snapshot, section == "Inputs" ? "" : "layout", name));
                if (Convert.ToHexString(SHA256.HashData(stream)) != file.GetProperty("Sha256").GetString())
                    throw new InvalidDataException($"Reference input changed: {name}");
            }
        }
        XNamespace asm = "urn:schemas-microsoft-com:asm.v1";
        XNamespace winrt = "urn:schemas-microsoft-com:winrt.v1";
        var manifest = new XElement(asm + "assembly", new XAttribute("manifestVersion", "1.0"));
        var xml = XDocument.Load(Path.Combine(snapshot, "test-registrations.xml"));
        foreach (var server in xml.Descendants().Where(e => e.Name.LocalName == "InProcessServer"))
        {
            var path = server.Elements().Single(e => e.Name.LocalName == "Path").Value;
            if (!File.Exists(Path.Combine(snapshot, "layout", "runtimes", "win10-x64", "native", path))) continue;
            var file = new XElement(asm + "file", new XAttribute("name", path));
            foreach (var type in server.Elements().Where(e => e.Name.LocalName == "ActivatableClass"))
            {
                file.Add(new XElement(winrt + "activatableClass", new XAttribute("name", type.Attribute("ActivatableClassId")!.Value),
                    new XAttribute("threadingModel", type.Attribute("ThreadingModel")!.Value)));
            }
            manifest.Add(file);
        }
        manifest.Save(output);
    }

    internal static void Client(string root)
    {
        var files = new[] { "LegacyApp.exe", "View.xbf" }.Select(name =>
        {
            using var stream = File.OpenRead(Path.Combine(root, "app", name));
            return new { Name = name, Sha256 = Convert.ToHexString(SHA256.HashData(stream)) };
        });
        File.WriteAllText(Path.Combine(root, "client.json"), JsonSerializer.Serialize(files));
    }
}
