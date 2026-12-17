// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using Microsoft.VisualStudio.TestTools.UnitTesting;
using static WinUI.Compatibility.Comparison;

namespace WinUI.Compatibility;

[TestClass, TestCategory("XamlIslands")]
public sealed class IslandTests
{
    private static readonly Lazy<string> Old = new(() => Prepare(old: true));
    private static readonly Lazy<string> New = new(() => Prepare(old: false));

    private static string Prepare(bool old)
    {
        string dir = Stage("XamlIslands", old);
        foreach (var file in new[] { "IslandApp.exe", "Custom.xbf", "Scene.xbf" })
            Copy(Path.Combine(Client, "app", file), Path.Combine(dir, file));
        StageThemes(dir);
        return dir;
    }

    [TestMethod, TestCategory("Functional")]
    [DataRow("app")]
    [DataRow("metadata")]
    [DataRow("themes")]
    [DataRow("automation")]
    [DataRow("reconnect")]
    [DataRow("keyboard")]
    [DataRow("focus")]
    [DataRow("resources")]
    [DataRow("navigation")]
    [DataRow("selection")]
    public Task Functional(string scenario) => Compare(scenario);

    [TestMethod, TestCategory("Rendering")]
    [DataRow("hidden")]
    [DataRow("visible")]
    [DataRow("sequential")]
    [DataRow("concurrent")]
    [DataRow("pixels")]
    [DataRow("states")]
    [DataRow("implicit")]
    public Task Rendering(string scenario) => Compare(scenario);

    internal static string VerifyResources(string[] lines, bool old, string log)
    {
        string result = lines.Single(line => line.StartsWith("result resources ", StringComparison.Ordinal));
        var status = Channel == "Preview" ? "00000000" : "80070057";
        string prefix = $"result resources 716 {status} 1 40 15 ";
        StringAssert.StartsWith(result, prefix);
        Assert.IsTrue(result.Length > prefix.Length);
        if (old && !lines.Contains("restored size 716"))
            Console.WriteLine($"Legacy dictionary retained realized keys after a source change. See {log}");
        else CollectionAssert.Contains(lines, "restored size 716");
        return result;
    }

    private static async Task Compare(string scenario)
    {
        async Task<(string Result, string? Raster, byte[]? Pixels)> Invoke(bool old)
        {
            string dir = old ? Old.Value : New.Value;
            string log = Path.Combine(dir, scenario + ".log");
            var lines = await Run(dir, "IslandApp.exe", log, 0, old ? [scenario] : [scenario, Candidate]);
            string Single(string prefix) => lines.Single(x => x.StartsWith(prefix, StringComparison.Ordinal));
            if (scenario is "metadata" or "resources" or "navigation" or "selection" or "states" or "implicit")
            {
                var lifetime = Single("metadata lifetime ");
                if (old && lifetime == "metadata lifetime SCLQ")
                    Console.WriteLine($"Legacy metadata cache retained the application after shutdown. See {log}");
                else Assert.AreEqual("metadata lifetime SCLQR", lifetime, log);
            }
            string result = scenario == "resources" ? VerifyResources(lines, old, log) : Single($"result {scenario} ");
            if (scenario is not ("states" or "implicit")) return (result, null, null);
            var pixels = Convert.FromHexString(Single("bitmap ")[7..]);
            Assert.AreEqual(24 * 13 * 4, pixels.Length, log);
            return (result, Single("raster "), pixels);
        }

        var expected = await Invoke(old: true);
        if (Environment.GetEnvironmentVariable("WINUI_BASELINE_ONLY") == "true") return;
        var actual = await Invoke(old: false);
        Assert.AreEqual(expected.Result, actual.Result, scenario);
        Assert.AreEqual(expected.Raster, actual.Raster, scenario);
        if (expected.Pixels == null) return;
        Assert.IsNotNull(actual.Pixels);
        // The original alpha mask and Direct2D can round antialiased corners differently.
        for (int i = 0; i < expected.Pixels.Length; ++i)
        {
            int x = i / 4 % 24, y = i / 96;
            bool corner = (x < 5 || x >= 19) && (y < 5 || y >= 8);
            if (Math.Abs(expected.Pixels[i] - actual.Pixels[i]) > (corner ? 1 : 0))
                Assert.Fail($"{scenario} pixel ({x},{y}) channel {i % 4}: {expected.Pixels[i]} vs {actual.Pixels[i]}");
        }
    }
}
