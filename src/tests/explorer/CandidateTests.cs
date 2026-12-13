// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Diagnostics;
using Microsoft.VisualStudio.TestTools.UnitTesting;

[assembly: DoNotParallelize]

namespace WinUI.Tests;

[TestClass]
public sealed class CandidateTests
{
    private static readonly string Root = Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "..", ".."));

    private static async Task Run(string file, string arguments = "", string? report = null)
    {
        string path = Path.Combine(Root, file);
        var start = new ProcessStartInfo(path, arguments)
        {
            UseShellExecute = false,
            WorkingDirectory = Path.GetDirectoryName(path)!,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = true
        };
        if (report != null) start.Environment["WINUI_SAMPLE_REPORT"] = report;
        using var process = Process.Start(start) ?? throw new InvalidOperationException(path);
        var output = process.StandardOutput.ReadToEndAsync();
        var errors = process.StandardError.ReadToEndAsync();
        using var deadline = new CancellationTokenSource(TimeSpan.FromMinutes(2));
        try { await process.WaitForExitAsync(deadline.Token); }
        catch (OperationCanceledException)
        {
            process.Kill(entireProcessTree: true);
            throw new TimeoutException($"{path} {arguments}");
        }
        string details = await output + await errors;
        if (report != null && File.Exists(report)) details += await File.ReadAllTextAsync(report);
        Assert.AreEqual(0, process.ExitCode, $"{file} {arguments}: {details}");
    }

    [TestMethod]
    [DataRow("values")]
    [DataRow("factories")]
    [DataRow("ownership")]
    [DataRow("brushes")]
    [DataRow("tracker")]
    [DataRow("deferred")]
    public Task Core(string group) => Run(@"candidate\CandidateTests.exe", group);

    [TestMethod]
    [DataRow("values")]
    [DataRow("layout")]
    [DataRow("input")]
    [DataRow("automation")]
    [DataRow("controls")]
    [DataRow("roots")]
    public Task Integration(string group) => Run(@"candidate\IntegrationTests.exe", group);

    [TestMethod]
    [DataRow("LifetimeTests", "managed", "managed")]
    [DataRow("LifetimeTests", "managed", "native")]
    [DataRow("LifetimeTests", "native", "managed")]
    [DataRow("LifetimeTests", "native", "native")]
    [DataRow("LifetimeTests", "derived", "managed")]
    [DataRow("LifetimeTests", "derived", "native")]
    [DataRow("LegacyTests", "managed", "managed")]
    [DataRow("LegacyTests", "managed", "native")]
    [DataRow("LegacyTests", "native", "managed")]
    [DataRow("LegacyTests", "native", "native")]
    [DataRow("LegacyTests", "derived", "managed")]
    [DataRow("LegacyTests", "derived", "native")]
    public Task Lifetime(string client, string construction, string owner) =>
        Run(Path.Combine("bin", client, client + ".exe"), $"{construction} {owner}");

    [TestMethod, TestCategory("Desktop")]
    public async Task Sample()
    {
        var report = Path.GetTempFileName();
        try
        {
            await Run(@"bin\Candidate\Candidate.exe", report: report);
            string[] lines = await File.ReadAllLinesAsync(report);
            string directory = Path.Combine(Root, "bin", "Candidate");
            Assert.AreEqual(Path.Combine(directory, "WinUI.Candidate.dll"), lines[0], true);
            Assert.AreEqual(Path.Combine(directory, "System", "ThemeResources.xbf"), lines[1], true);
            CollectionAssert.AreEqual(File.ReadAllBytes(Path.Combine(Root, "candidate", "WinUI.Candidate.dll")),
                File.ReadAllBytes(lines[0]));
        }
        finally { File.Delete(report); }
    }
}
