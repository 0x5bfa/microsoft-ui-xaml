// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Diagnostics;
using System.Text.Json;
using Microsoft.VisualStudio.TestTools.UnitTesting;
using static WinUI.Compatibility.Comparison;

namespace WinUI.Compatibility;

[TestClass, TestCategory("LegacyApp")]
public sealed class LegacyAppTests
{
    private sealed record ClientFile(string Name, string Sha256);
    private static readonly string? Frozen = Environment.GetEnvironmentVariable("WINUI_FROZEN_CLIENT");

    internal static void CopyClient(string source, string dir)
    {
        var files = Read<ClientFile[]>(Path.Combine(source, "client.json"));
        CollectionAssert.AreEquivalent(new[] { "LegacyApp.exe", "View.xbf" }, files.Select(x => x.Name).ToArray());
        foreach (var file in files)
            Copy(Path.Combine(source, "app", file.Name), Path.Combine(dir, file.Name), file.Sha256);
        Assert.IsFalse(File.Exists(Path.Combine(dir, "View.xaml")));
    }

    internal static readonly string[] Expected = [
        "result flyout 1 1 0 1 1 1 2", "result content 1 1", "result derived 1 1 1",
        "result pane 320 0", "result brush 1 0.5", "result xbf-style 3 3 32 3",
        "result xbf-template 35 69 103 1 1", "result xbf-layout 72 18", "result tree 1 1 1 1 0 1",
        "result binding 22 42 1", "result layout 29 52 22 48 16 29", "result peer 1 1 1",
        "result override 1 1 37 15", "result leaf 1 0", "result selection 2 2 1 0 0",
        "result command CE 1 1", "result toggle 1 0"];

    [TestMethod]
    public async Task SameClient()
    {
        bool frozen = !string.IsNullOrEmpty(Frozen);
        string source = frozen ? Path.GetFullPath(Frozen!) : Client;

        async Task<string[]> Invoke(bool old)
        {
            var dir = Stage("LegacyApp", old, resources: !frozen);
            CopyClient(source, dir);
            var lines = await Run(dir, "LegacyApp.exe", dir + ".log", 0, old ? [] : [Candidate]);
            string[] expected = old ? [Path.Combine(dir, "Microsoft.UI.Xaml.dll"),
                Path.Combine(dir, "Microsoft.UI.Xaml.Controls.dll")] : [Candidate];
            var loaded = lines.Where(x => x.StartsWith("module ", StringComparison.Ordinal)).Select(x => x[7..]).ToArray();
            CollectionAssert.AreEquivalent(expected.Select(x => x.ToUpperInvariant()).ToArray(),
                loaded.Select(x => x.ToUpperInvariant()).ToArray(), dir);
            File.WriteAllText(dir + ".modules.json", JsonSerializer.Serialize(loaded.Select(path => new
            {
                Path = path, Version = FileVersionInfo.GetVersionInfo(path).FileVersion, Sha256 = Hash(path)
            })));
            if (old || !frozen) CollectionAssert.Contains(lines, "xbf Action 72 73 84 2");
            return lines.Where(x => x.StartsWith("result ", StringComparison.Ordinal)).ToArray();
        }

        var baseline = await Invoke(old: true);
        CollectionAssert.AreEqual(frozen ? Expected[..5] : Expected, baseline, Channel);
        CollectionAssert.AreEqual(baseline, await Invoke(old: false), Channel);
    }

    [TestMethod, TestCategory("InvalidXbf")]
    public async Task RejectMalformedStreams()
    {
        string dir = Path.Combine(Output, "LegacyApp", "truncated");
        var files = Read<ClientFile[]>(Path.Combine(Client, "client.json"));
        foreach (var file in files)
        {
            Assert.IsTrue(file.Name is "LegacyApp.exe" or "View.xbf");
            Copy(Path.Combine(Client, "app", file.Name), Path.Combine(dir, file.Name), file.Sha256);
        }
        var view = Path.Combine(dir, "View.xbf");
        var bytes = File.ReadAllBytes(view);
        int end = checked(12 + (int)BitConverter.ToUInt32(bytes, 4));

        async Task Reject(byte[] invalid, string name)
        {
            File.WriteAllBytes(view, invalid);
            var lines = await Run(dir, "LegacyApp.exe", Path.Combine(dir, name + ".log"), 1, Candidate);
            StringAssert.StartsWith(lines.Last(), "error 80070057 ", name);
        }

        foreach (int size in new[] { 0, 7, 19, 128, end - 1, bytes.Length - 1 })
            await Reject(bytes[..size], size.ToString());
        // Root, dictionary, two styles and two templates each use a separate stream.
        uint count = BitConverter.ToUInt32(bytes, end);
        Assert.IsTrue(count >= 6 && count <= (bytes.Length - end - 4) / 8);
        for (int i = 0; i < count; i++)
        {
            byte[] invalid = (byte[])bytes.Clone();
            BitConverter.GetBytes(uint.MaxValue).CopyTo(invalid, end + 8 + 8 * i);
            await Reject(invalid, $"stream-{i}");
        }
        BitConverter.GetBytes(0u).CopyTo(bytes, end + 12);
        await Reject(bytes, "overlap");
    }
}
