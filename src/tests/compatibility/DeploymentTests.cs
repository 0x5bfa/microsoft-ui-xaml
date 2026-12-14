// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.IO.Compression;
using System.Reflection.PortableExecutable;
using System.Runtime.InteropServices;
using System.Xml.Linq;
using Microsoft.VisualStudio.TestTools.UnitTesting;
using static WinUI.Compatibility.Comparison;

namespace WinUI.Compatibility;

[TestClass, TestCategory("Deployment")]
public sealed class DeploymentTests
{
    private const string Core = "Microsoft.UI.Xaml.dll";
    private const string Controls = "Microsoft.UI.Xaml.Controls.dll";
    private const string Charts = "Microsoft.UI.Xaml.Controls.Charts.dll";
    private const string Editor = "WinUIEdit.dll";
    private const string Pri = "Microsoft.UI.Xaml.Controls.pri";
    private const string Winmd = "lib/uap10.0/Microsoft.UI.Xaml.winmd";
    private const string Manifest = "build/native/Microsoft.UI.Xaml.manifest";
    private const string Registrations = "build/native/Microsoft.UI.Xaml.registrations.xml";
    private const string Props = "build/native/Microsoft.UI.Xaml.props";
    private const string Themes = "Microsoft.UI.Xaml/Themes";
    private static readonly XNamespace Assembly = "urn:schemas-microsoft-com:asm.v1";
    private static readonly XNamespace Winrt = "urn:schemas-microsoft-com:winrt.v1";
    private static readonly XNamespace Appx = "http://schemas.microsoft.com/appx/manifest/foundation/windows10";
    private static readonly StringComparer Paths = StringComparer.OrdinalIgnoreCase;

    [TestMethod]
    public Task FreshInstall() => Deploy(update: false);

    [TestMethod]
    public Task UpdateAndRollback() => Deploy(update: true);

    private static async Task Deploy(bool update)
    {
        Assert.AreEqual(Architecture.X64, RuntimeInformation.ProcessArchitecture);
        string zip = Required("WINUI_DEPLOYMENT_ZIP");
        bool component = Paths.Equals(Path.GetExtension(zip), ".nupkg");
        var temp = Directory.CreateTempSubdirectory("WinUI-Deployment-");
        try
        {
            string app = Path.Combine(temp.FullName, "app");
            string old = Path.Combine(temp.FullName, "m0");
            string package = Path.Combine(temp.FullName, "package");
            LegacyAppTests.CopyClient(Client, app);
            Copy(Path.Combine(Client, "app", "IslandApp.exe"), Path.Combine(app, "IslandApp.exe"));

            // Only platform prerequisites stay in the app directory. M0 has
            // localized XAML satellites under language subdirectories too.
            foreach (var (source, relative, hash) in NativeFiles())
            {
                bool xaml = relative.StartsWith("Microsoft.UI.Xaml", StringComparison.OrdinalIgnoreCase) ||
                    Path.GetFileName(relative).StartsWith("Microsoft.UI.Xaml", StringComparison.OrdinalIgnoreCase);
                if (!xaml || update) Copy(source, Path.Combine(xaml ? old : app, relative), hash);
            }
            CopyReference("test-registrations.xml", Path.Combine(old, Registrations), layout: false);
            var servers = Servers(Path.Combine(old, Registrations)).ToArray();
            var platform = servers.Where(s => File.Exists(Path.Combine(app, s.Dll))).ToArray();
            var xamlServers = servers.Where(s => s.Dll.StartsWith("Microsoft.UI.Xaml.", StringComparison.OrdinalIgnoreCase)).ToArray();
            var expected = xamlServers.SelectMany(s => s.Classes).ToArray();
            CollectionAssert.AllItemsAreUnique(expected.Select(r => r.Name).ToArray());
            Assert.AreEqual(Channel == "Preview" ? 797 : 778, expected.Length);
            Assert.AreEqual(16, expected.Count(r => r.Dll == Charts));

            var client = Inventory(app);
            string candidate = ExtractPackage(zip, package, expected, component);
            Prepare(candidate, platform);
            var next = Inventory(candidate);
            // Use the archived platform's editor in both phases of the comparison.
            if (component) next.Remove(Editor);
            if (!update)
            {
                Install(app, candidate, next, client);
                await Verify(app, "fresh", old: false);
                return;
            }

            CopyReference(Winmd, Path.Combine(old, Winmd), layout: true);
            StageThemes(old);
            CreateManifest(xamlServers).Save(Path.Combine(old, Manifest));
            Prepare(old, platform);
            var previous = Inventory(old);
            Install(app, old, previous, client);
            var initial = Inventory(app);
            var baseline = await Verify(app, "baseline", old: true);
            try
            {
                Install(app, candidate, next, client, previous);
                Assert.AreEqual(baseline, await Verify(app, "updated", old: false));
            }
            finally
            {
                // Restore the entire distribution even if activation or a
                // resource lookup failed after the overwrite.
                Install(app, old, previous, client, next);
                CheckInventory(app, initial);
                Assert.AreEqual(baseline, await Verify(app, "restored", old: true));
            }
        }
        finally { temp.Delete(recursive: true); }
    }

    private sealed record Registration(string Name, string Model, string Dll);
    private sealed record Server(string Dll, Registration[] Classes);

    private static IEnumerable<Server> Servers(string path)
    {
        foreach (var server in XDocument.Load(path).Descendants(Appx + "InProcessServer"))
        {
            string dll = server.Element(Appx + "Path")!.Value;
            Assert.AreEqual(Path.GetFileName(dll), dll, path);
            yield return new Server(dll, server.Elements(Appx + "ActivatableClass")
                .Select(c => new Registration(c.Attribute("ActivatableClassId")!.Value,
                    c.Attribute("ThreadingModel")!.Value, dll)).ToArray());
        }
    }

    private static XElement CreateManifest(IEnumerable<Server> servers) =>
        new XElement(Assembly + "assembly", new XAttribute("manifestVersion", "1.0"),
            servers.Select(s => new XElement(Assembly + "file", new XAttribute("name", s.Dll),
                s.Classes.Select(c => new XElement(Winrt + "activatableClass",
                    new XAttribute("name", c.Name), new XAttribute("threadingModel", c.Model))))));

    private static void Prepare(string image, Server[] platform)
    {
        // Compose the shipped XAML manifest with the unchanged M0 platform
        // registrations. Run both processes against this exact local file.
        var manifest = XElement.Load(Path.Combine(image, Manifest));
        Assert.AreEqual(Assembly + "assembly", manifest.Name);
        var merged = CreateManifest(platform);
        merged.Add(manifest.Elements(Assembly + "file"));
        merged.Save(Path.Combine(image, "Deployment.manifest"));
        Copy(Path.Combine(image, Pri), Path.Combine(image, "resources.pri"));
    }

    private static string ExtractPackage(string zip, string package, Registration[] reference, bool component)
    {
        // ExtractToDirectory rejects entries outside the staging directory.
        using var archive = ZipFile.OpenRead(zip);
        foreach (var entry in archive.Entries)
            Assert.IsFalse(entry.FullName.Contains(':'), entry.FullName);
        archive.ExtractToDirectory(package);
        string native = Path.Combine(package, component ? "runtimes-framework" : "runtimes", "win-x64", "native");
        string[] nativeDlls = component ? [Core, Charts, Editor] : [Core, Charts];
        var dlls = Directory.GetFiles(component ? native : package, "*.dll", SearchOption.AllDirectories);
        CollectionAssert.AreEquivalent(nativeDlls.Select(dll => Path.Combine(native, dll)).ToArray(), dlls);
        foreach (string dll in dlls)
        {
            using var pe = new PEReader(File.OpenRead(dll));
            Assert.AreEqual(Machine.Amd64, pe.PEHeaders.CoffHeader.Machine, dll);
        }
        Assert.AreEqual(Hash(Candidate), Hash(Path.Combine(native, Core)), zip);
        CheckResources(native, nativeDlls);
        foreach (string item in new[] { Manifest, Registrations, Props, Winmd })
        {
            string built = item == Winmd ? Path.Combine(Root, "metadata", "public", Path.GetFileName(item))
                : Path.Combine(Root, "candidate", "mux", Path.GetFileName(item));
            string packagedItem = component && item == Winmd ? Path.Combine("metadata", Path.GetFileName(Winmd)) : item;
            Copy(Path.Combine(package, packagedItem), Path.Combine(native, item), Hash(built));
        }

        var manifest = XElement.Load(Path.Combine(native, Manifest));
        var files = manifest.Elements(Assembly + "file").ToArray();
        CollectionAssert.AreEquivalent(new[] { Core, Charts }, files.Select(f => f.Attribute("name")!.Value).ToArray());
        var classes = files.SelectMany(f => f.Elements(Winrt + "activatableClass")
            .Select(c => new Registration(c.Attribute("name")!.Value, c.Attribute("threadingModel")!.Value,
                f.Attribute("name")!.Value)));
        var metadata = XElement.Load(Path.Combine(native, Props)).Descendants("WinUIRuntimeClass")
            .Select(c => new Registration(c.Attribute("Include")!.Value, c.Attribute("ThreadingModel")!.Value,
                c.Attribute("ImplementationDll")!.Value));
        var expected = reference.Select(r => r.Dll == Charts ? r : r with { Dll = Core }).ToArray();
        CollectionAssert.AreEquivalent(expected, classes.ToArray(), Manifest);
        CollectionAssert.AreEquivalent(expected, metadata.ToArray(), Props);
        CollectionAssert.AreEquivalent(expected, Servers(Path.Combine(native, Registrations))
            .SelectMany(s => s.Classes).ToArray(), Registrations);
        if (component)
        {
            string fragment = Path.Combine(package, "runtimes-framework", "package.appxfragment");
            Assert.AreEqual(Appx + "Fragment", XDocument.Load(fragment).Root!.Name);
            CollectionAssert.AreEquivalent(expected, Servers(fragment).SelectMany(s => s.Classes).ToArray(), fragment);
        }

        Copy(Path.Combine(native, Themes, "themeresources.xbf"), Path.Combine(native, "themeresources.xbf"));
        return native;
    }

    private static void CheckResources(string native, string[] nativeDlls)
    {
        // Match the Pack inputs for this channel. In particular a left-over
        // Preview dictionary or an M0 satellite must not enter a Final ZIP.
        List<string> files = [Pri, "Microsoft.UI.Xaml/Assets/map.html", "Microsoft.UI.Xaml/Assets/NoiseAsset_256X256_PNG.png",
            "System/NineGridFocusGlow.png", "System/Styles.xbf", "System/Styles_perf2026.xbf",
            "System/ThemeResources.xbf", "System/ThemeResources_perf2026.xbf",
            "Microsoft.UI.Xaml/DensityStyles/Compact.xbf", "Microsoft.UI.Xaml/DensityStyles/CompactDatePickerTimePickerFlyout.xbf"];
        List<string> themes = ["generic", "generic_perf2026", "themeresources", "themeresources_perf2026"];
        if (Channel == "Preview")
        {
            files.Add("Microsoft.UI.Xaml.Controls.Tabular.pri");
            themes.Add("compact_themeresources");
            files.AddRange(themes.Select(t => $"Microsoft.UI.Xaml.Controls.Tabular/Themes/{t}.xbf"));
        }
        files.AddRange(themes.Select(t => $"{Themes}/{t}.xbf"));
        const string chartPri = "Microsoft.UI.Xaml.Controls.Charts.pri";
        var actual = Directory.EnumerateFiles(native, "*", SearchOption.AllDirectories)
            .Select(p => Path.GetRelativePath(native, p).Replace('\\', '/')).ToArray();
        CollectionAssert.AreEquivalent(files.Concat(nativeDlls).Append(chartPri).ToArray(), actual, Channel);
        Assert.IsTrue(new FileInfo(Path.Combine(native, chartPri)).Length > 0, chartPri);
        foreach (var file in files)
        {
            var deployed = Path.Combine(native, file);
            Assert.IsTrue(new FileInfo(deployed).Length > 0, file);
            Assert.AreEqual(Hash(Path.Combine(Root, "resources", "native", file)), Hash(deployed), file);
        }
    }

    private static Dictionary<string, string> Inventory(string dir) =>
        Directory.EnumerateFiles(dir, "*", SearchOption.AllDirectories)
            .ToDictionary(path => Path.GetRelativePath(dir, path), Hash, Paths);

    private static void CheckInventory(string app, Dictionary<string, string> expected)
    {
        var installed = Inventory(app);
        foreach (var (name, hash) in expected)
        {
            Assert.IsTrue(installed.TryGetValue(name, out string? actual), name);
            Assert.AreEqual(hash, actual, name);
        }
        foreach (var extra in installed.Keys.Except(expected.Keys, Paths)) Assert.Fail($"Stale file: {extra}");
    }

    private static void Install(string app, string image, Dictionary<string, string> incoming,
        Dictionary<string, string> client, Dictionary<string, string>? outgoing = null)
    {
        // No process is running during a transition. Overwrite shared files in
        // place and retire only files owned by the previous distribution.
        var expected = new Dictionary<string, string>(client, Paths);
        foreach (var (file, hash) in incoming) expected.Add(file, hash);
        if (outgoing != null)
        {
            foreach (var file in outgoing.Keys.Except(incoming.Keys, Paths))
            {
                string path = Path.Combine(app, file);
                if (!File.Exists(path)) continue;
                File.Delete(path);
                var dir = Path.GetDirectoryName(path);
                while (dir != null && dir.StartsWith(app + Path.DirectorySeparatorChar, StringComparison.OrdinalIgnoreCase))
                {
                    if (Directory.EnumerateFileSystemEntries(dir).Any()) break;
                    Directory.Delete(dir);
                    dir = Path.GetDirectoryName(dir);
                }
            }
        }
        foreach (var file in incoming.Keys)
        {
            var target = Path.Combine(app, file);
            Directory.CreateDirectory(Path.GetDirectoryName(target)!);
            File.Copy(Path.Combine(image, file), target, overwrite: true);
        }
        CheckInventory(app, expected);
    }

    private static async Task<string> Verify(string app, string phase, bool old)
    {
        await Phone.Verify(app, phase, old);

        async Task<string[]> Invoke(string exe, params string[] args)
        {
            string log = Path.Combine(Path.GetDirectoryName(app)!, $"{phase}-{exe}.log");
            try
            {
                var lines = await Run(app, exe, log, 0, args);
                CollectionAssert.Contains(lines, "deployment string Success icon", phase);
                const string prefix = "deployment module ";
                var loaded = lines.Where(s => s.StartsWith(prefix, StringComparison.Ordinal))
                    .Select(s => s[prefix.Length..].ToUpperInvariant()).ToArray();
                List<string> modules = old ? [Core, Controls] : [Core];
                // Baseline controls and themes can load these app-local servers on demand.
                if (old)
                {
                    string[] optional = Channel == "Preview" ? ["Microsoft.UI.Xaml.Phone.dll", Charts,
                        "Microsoft.UI.Xaml.Controls.Tabular.dll"] : ["Microsoft.UI.Xaml.Phone.dll", Charts];
                    modules.AddRange(optional.Where(name => loaded.Contains(Path.Combine(app, name).ToUpperInvariant())));
                }
                CollectionAssert.AreEquivalent(modules.Select(name => Path.Combine(app, name).ToUpperInvariant()).ToArray(),
                    loaded, phase);
                return lines;
            }
            finally
            {
                if (File.Exists(log)) Console.WriteLine($"{Channel} {phase} {exe}\n{File.ReadAllText(log)}");
            }
        }

        var client = await Invoke("LegacyApp.exe", "--deployment");
        CollectionAssert.Contains(client, "xbf Action 72 73 84 2", phase);
        CollectionAssert.AreEqual(LegacyAppTests.Expected,
            client.Where(s => s.StartsWith("result ", StringComparison.Ordinal)).ToArray(), phase);
        var resources = await Invoke("IslandApp.exe", "resources", "--deployment");
        if (!old) CollectionAssert.Contains(resources, "metadata lifetime SCLQR", phase);
        return IslandTests.VerifyResources(resources, old, phase);
    }
}
