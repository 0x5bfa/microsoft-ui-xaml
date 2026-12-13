// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Xml.Linq;
using Microsoft.VisualStudio.TestTools.UnitTesting;
using static WinUI.Compatibility.Comparison;

namespace WinUI.Compatibility;

internal static class Phone
{
    internal static async Task Verify(string app, string phase, bool old)
    {
        const string legacy = "Microsoft.UI.Xaml.Phone.dll";
        const string core = "Microsoft.UI.Xaml.dll";
        XNamespace winrt = "urn:schemas-microsoft-com:winrt.v1";
        var fixture = XElement.Load(Path.Combine(AppContext.BaseDirectory, "Phone", "app.manifest")).Elements().Single();
        Assert.AreEqual(legacy, (string?)fixture.Attribute("name"));
        var entries = fixture.Elements(winrt + "activatableClass").ToArray();
        var names = entries.Select(c => c.Attribute("name")!.Value).ToArray();
        Assert.AreEqual(31, names.Length);
        CollectionAssert.AllItemsAreUnique(names);

        var path = Path.Combine(app, "Deployment.manifest");
        var original = File.ReadAllBytes(path);
        var manifest = XElement.Load(path);
        var classes = manifest.Descendants(winrt + "activatableClass")
            .ToDictionary(c => c.Attribute("name")!.Value);
        string server = old ? legacy : core;
        foreach (var entry in entries)
        {
            string name = entry.Attribute("name")!.Value;
            Assert.AreEqual(server, (string?)classes[name].Parent!.Attribute("name"), name);
            Assert.AreEqual((string?)entry.Attribute("threadingModel"), (string?)classes[name].Attribute("threadingModel"), name);
        }
        // Exercise the actual windows-rs file element on M0. After the update
        // use only the registrations from the installed product manifest.
        if (old) classes[names[0]].Parent!.ReplaceWith(fixture);
        Assert.AreEqual(old, File.Exists(Path.Combine(app, legacy)));
        var log = Path.Combine(Path.GetDirectoryName(app)!, $"{phase}-phone.log");
        try
        {
            if (old) manifest.Save(path);
            var lines = await Run(app, "LegacyApp.exe", log, 0, ["--phone", .. names]);
            CollectionAssert.AreEqual(names.Select(n => "factory " + n).ToArray(), lines.Take(names.Length).ToArray(), phase);
            Assert.AreEqual("server " + Path.Combine(app, server), lines.Last(), ignoreCase: true);
        }
        finally
        {
            if (old) File.WriteAllBytes(path, original);
            if (File.Exists(log)) Console.WriteLine($"{Channel} {phase} Phone\n{File.ReadAllText(log)}");
        }
    }
}
