// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Diagnostics;
using System.Security.Cryptography;
using System.Text.Json;
using Microsoft.VisualStudio.TestTools.UnitTesting;

[assembly: DoNotParallelize]

namespace WinUI.Compatibility;

// Each run has a fresh layout. Only the child processes load XAML.
internal static class Comparison
{
    private sealed record Payload(string Path, string Sha256);
    private sealed record Package(string Machine, string Channel, Payload[] Files, Payload[] Inputs);
    private const string Native = "runtimes/win10-x64/native/";
    internal static readonly string Root = Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "..", ".."));
    public static readonly string Reference = Required("WINUI_REFERENCE");
    private static readonly Package Product = Read<Package>(Path.Combine(Reference, "product.json"));
    public static readonly string Output = Required("WINUI_COMPARISON_RESULTS");
    public static readonly string Client = Path.Combine(Root, "comparison");
    public static readonly string Candidate = Path.Combine(Root, "candidate", "WinUI.Candidate.dll");
    public static string Channel => Product.Channel;

    static Comparison()
    {
        Assert.AreEqual("Amd64", Product.Machine);
        Assert.AreEqual(Path.GetFileName(Path.TrimEndingDirectorySeparator(Reference)), Channel);
        Assert.IsTrue(Channel is "Final" or "Preview");
    }

    internal static string Required(string name) => Environment.GetEnvironmentVariable(name) is { Length: > 0 } value
        ? Path.GetFullPath(value) : throw new InvalidOperationException($"Set {name} for the compatibility run.");

    public static T Read<T>(string path) => JsonSerializer.Deserialize<T>(File.ReadAllBytes(path))
        ?? throw new InvalidDataException(path);

    public static string Hash(string path)
    {
        using var stream = File.OpenRead(path);
        return Convert.ToHexString(SHA256.HashData(stream));
    }

    public static void Copy(string source, string destination, string? hash = null)
    {
        Directory.CreateDirectory(Path.GetDirectoryName(destination)!);
        File.Copy(source, destination);
        if (hash != null) Assert.AreEqual(hash, Hash(destination), source);
    }

    internal static void CopyReference(string name, string destination, bool layout)
    {
        var file = (layout ? Product.Files : Product.Inputs).Single(f => f.Path == name);
        Copy(Path.Combine(Reference, layout ? "layout" : "", name), destination, file.Sha256);
    }

    internal static IEnumerable<(string Source, string Relative, string Sha256)> NativeFiles()
    {
        foreach (var file in Product.Files)
        {
            if (!file.Path.StartsWith(Native, StringComparison.OrdinalIgnoreCase)) continue;
            string relative = file.Path[Native.Length..];
            if (Path.IsPathRooted(relative) || relative.Contains(':') ||
                relative.Split('/', '\\').Any(segment => segment is "" or ".." or "."))
                throw new InvalidDataException(file.Path);
            yield return (Path.Combine(Reference, "layout", file.Path), relative, file.Sha256);
        }
    }

    public static string Stage(string suite, bool old, bool resources = true)
    {
        string dir = Path.Combine(Output, suite, old ? "old" : "candidate");
        Assert.IsFalse(Directory.Exists(dir), $"Reused test layout {dir}");
        Directory.CreateDirectory(dir);
        if (old || suite == "XamlIslands")
        {
            foreach (var (source, relative, hash) in NativeFiles())
            {
                if (!old && relative.StartsWith("Microsoft.UI.Xaml", StringComparison.OrdinalIgnoreCase)) continue;
                Copy(source, Path.Combine(dir, relative), hash);
            }
        }
        if (old && resources)
            Copy(Path.Combine(dir, "Microsoft.UI.Xaml.Controls.pri"), Path.Combine(dir, "resources.pri"));
        return dir;
    }

    public static void StageThemes(string dir)
    {
        var hashes = Read<Dictionary<string, string>>(Path.Combine(Reference, "themes.json"));
        string folder = Path.Combine(dir, "Microsoft.UI.Xaml", "Themes");
        foreach (var item in new[] { "themeresources", "generic", "themeresources_perf2026",
            "generic_perf2026", "compact_themeresources", "System/ThemeResources", "System/Styles" })
        {
            if (item == "compact_themeresources" && Channel != "Preview") continue;
            var name = item + ".xbf";
            Copy(Path.Combine(Reference, "themes", name),
                Path.Combine(item.StartsWith("System/", StringComparison.Ordinal) ? dir : folder, name), hashes[item]);
        }
        Copy(Path.Combine(folder, "themeresources.xbf"), Path.Combine(dir, "themeresources.xbf"));
    }

    public static async Task<string[]> Run(string dir, string exe, string log, int exit, params string[] arguments)
    {
        var start = new ProcessStartInfo(Path.Combine(dir, exe))
        {
            WorkingDirectory = dir,
            UseShellExecute = false,
            RedirectStandardOutput = true,
            StandardOutputEncoding = System.Text.Encoding.UTF8,
            RedirectStandardError = true,
            CreateNoWindow = true
        };
        foreach (var argument in arguments) start.ArgumentList.Add(argument);
        using var process = Process.Start(start) ?? throw new InvalidOperationException(start.FileName);
        var output = process.StandardOutput.ReadToEndAsync();
        var errors = process.StandardError.ReadToEndAsync();
        using var deadline = new CancellationTokenSource(TimeSpan.FromMinutes(2));
        try { await process.WaitForExitAsync(deadline.Token); }
        catch (OperationCanceledException)
        {
            if (!process.HasExited) process.Kill(entireProcessTree: true);
            await process.WaitForExitAsync();
            throw new TimeoutException(log);
        }
        string text = await output;
        File.WriteAllText(log, text + await errors);
        Assert.AreEqual(exit, process.ExitCode, log);
        return text.Split(['\r', '\n'], StringSplitOptions.RemoveEmptyEntries);
    }
}
