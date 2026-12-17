// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Diagnostics;
using Microsoft.VisualStudio.TestTools.UnitTesting;

[assembly: DoNotParallelize]

namespace WinUI.Tests;

[TestClass]
public sealed class CandidateTests
{
    private static readonly string Root = Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "..", ".."));

    private static async Task<string> Run(string file, string arguments = "", string? report = null)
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
        return details;
    }

    [TestMethod]
    [DataRow("values")]
    [DataRow("appbar-button-properties")]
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
    [DataRow("path-fixture")]
    [DataRow("nested-style-fixture")]
    [DataRow("hit-test-fixture")]
    [DataRow("border-activate")]
    [DataRow("border-position-child")]
    [DataRow("canvas-activate")]
    [DataRow("canvas-tree-lifetime")]
    [DataRow("canvas-place-elements")]
    [DataRow("bitmap-icon-activate")]
    [DataRow("bitmap-icon-tree-lifetime")]
    [DataRow("bitmap-icon-properties")]
    [DataRow("appbar-element-container-activate")]
    [DataRow("appbar-element-container-tree-lifetime")]
    [DataRow("appbar-element-container-string-content")]
    [DataRow("appbar-element-container-element-content")]
    [DataRow("user-control-activate")]
    [DataRow("user-control-tree-lifetime")]
    [DataRow("user-control-content")]
    [DataRow("user-control-loading")]
    [DataRow("content-presenter-activate")]
    [DataRow("content-presenter-tree-lifetime")]
    [DataRow("content-presenter-defaults")]
    [DataRow("content-presenter-content")]
    [DataRow("content-presenter-content-template")]
    [DataRow("content-presenter-change-template")]
    [DataRow("content-presenter-template-selector")]
    [DataRow("content-presenter-transitions")]
    [DataRow("content-presenter-kerning")]
    [DataRow("content-presenter-text-properties")]
    [DataRow("content-presenter-border-chrome")]
    [DataRow("stack-panel-items-horizontal")]
    [DataRow("stack-panel-items-vertical")]
    [DataRow("stack-panel-variable-items-horizontal")]
    [DataRow("stack-panel-variable-items-vertical")]
    [DataRow("stack-panel-orientation-change")]
    [DataRow("stack-panel-auto-size")]
    [DataRow("stack-panel-min-size")]
    [DataRow("stack-panel-max-size")]
    [DataRow("stack-panel-snap-points")]
    [DataRow("stack-panel-insertion-vertical")]
    [DataRow("stack-panel-insertion-horizontal")]
    [DataRow("stack-panel-dependency-properties")]
    [DataRow("stack-panel-spacing")]
    [DataRow("stack-panel-border-chrome")]
    [DataRow("stack-panel-content-clipping")]
    [DataRow("stack-panel-automation-bounds")]
    [DataRow("stack-panel-load-more-vertical")]
    [DataRow("stack-panel-load-more-horizontal")]
    [DataRow("stack-panel-edge-load-vertical")]
    [DataRow("stack-panel-edge-load-horizontal")]
    [DataRow("stack-panel-list-reorder")]
    [DataRow("grid-definition-minimum")]
    [DataRow("grid-row-and-column-lengths")]
    [DataRow("grid-pixel-priority")]
    [DataRow("grid-auto-priority")]
    [DataRow("grid-negative-pixel-size")]
    [DataRow("grid-zero-dimensions")]
    [DataRow("grid-pixel-dimensions")]
    [DataRow("grid-pixel-rounding")]
    [DataRow("grid-equal-star-sizes")]
    [DataRow("grid-negative-star-weight")]
    [DataRow("grid-zero-star-weight")]
    [DataRow("grid-empty-auto-cell")]
    [DataRow("grid-proportional-star-sizes")]
    [DataRow("grid-column-span-scroll-viewport")]
    [DataRow("grid-negative-span")]
    [DataRow("grid-zero-span")]
    [DataRow("grid-partial-span")]
    [DataRow("grid-full-span")]
    [DataRow("grid-span-beyond-definitions")]
    [DataRow("grid-definition-content-property")]
    [DataRow("grid-layout-reattachment")]
    [DataRow("grid-minimum-definition-range")]
    [DataRow("grid-simple-border-chrome")]
    [DataRow("grid-complex-border-chrome")]
    [DataRow("grid-spacing")]
    [DataRow("grid-spacing-with-spans")]
    [DataRow("easing-samples")]
    [DataRow("easing-BackEase")]
    [DataRow("easing-BounceEase")]
    [DataRow("easing-CircleEase")]
    [DataRow("easing-CubicEase")]
    [DataRow("easing-ElasticEase")]
    [DataRow("easing-ExponentialEase")]
    [DataRow("easing-PowerEase")]
    [DataRow("easing-QuadraticEase")]
    [DataRow("easing-QuarticEase")]
    [DataRow("easing-QuinticEase")]
    [DataRow("easing-SineEase")]
    [DataRow("visual-transition-empty")]
    [DataRow("visual-transition-default-group")]
    [DataRow("visual-transition-to-only")]
    [DataRow("visual-transition-from-only")]
    [DataRow("visual-transition-both")]
    [DataRow("visual-transition-exclusion")]
    [DataRow("visual-transition-group-fallback")]
    [DataRow("visual-transition-scoring")]
    [DataRow("adaptive-qualifier-shared-context")]
    [DataRow("adaptive-qualifier-min-width")]
    [DataRow("adaptive-qualifier-min-height")]
    [DataRow("adaptive-qualifier-width-height")]
    [DataRow("focus-selection-interaction")]
    [DataRow("focus-selection-navigation-direction")]
    [DataRow("focus-selection-keyboard-arrows")]
    [DataRow("focus-selection-directional-candidate")]
    [DataRow("focus-selection-no-candidate")]
    [DataRow("focus-selection-inherited-mode")]
    [DataRow("focus-selection-disabled-mode")]
    [DataRow("focus-selection-non-visual")]
    [DataRow("text-highlight-non-overlapped")]
    [DataRow("text-highlight-overlap-next-partial")]
    [DataRow("text-highlight-overlap-prev-partial")]
    [DataRow("text-highlight-overlap-next-full")]
    [DataRow("text-highlight-overlap-equal-full")]
    [DataRow("text-highlight-overlap-equal-partial")]
    [DataRow("text-highlight-overlap-equal-multiple")]
    [DataRow("text-highlight-overlap-inner")]
    [DataRow("text-highlight-overlap1")]
    [DataRow("text-highlight-overlap-multiple")]
    [DataRow("relative-panel-horizontal-dependency-resolution")]
    [DataRow("relative-panel-vertical-dependency-resolution")]
    [DataRow("relative-panel-downward-precedence")]
    [DataRow("relative-panel-upward-precedence")]
    [DataRow("relative-panel-rightward-precedence")]
    [DataRow("relative-panel-leftward-precedence")]
    [DataRow("relative-panel-vertically-floating-and-overlapping")]
    [DataRow("relative-panel-horizontally-floating-and-overlapping")]
    [DataRow("relative-panel-above-and-out-of-panel")]
    [DataRow("relative-panel-below-and-out-of-panel")]
    [DataRow("relative-panel-left-and-out-of-panel")]
    [DataRow("relative-panel-right-and-out-of-panel")]
    [DataRow("relative-panel-vertical-multi-directional-leaf")]
    [DataRow("relative-panel-horizontal-multi-directional-leaf")]
    [DataRow("relative-panel-above-vertically-centered-root")]
    [DataRow("relative-panel-below-vertically-centered-root")]
    [DataRow("relative-panel-left-of-horizontally-centered-root")]
    [DataRow("relative-panel-right-of-horizontally-centered-root")]
    [DataRow("relative-panel-vertically-centered-chains")]
    [DataRow("relative-panel-horizontally-centered-chains")]
    [DataRow("relative-panel-simultaneous-top-and-bottom-alignment")]
    [DataRow("relative-panel-simultaneous-left-and-right-alignment")]
    [DataRow("relative-panel-simultaneous-top-and-bottom-alignment-to-chains")]
    [DataRow("relative-panel-simultaneous-left-and-right-alignment-to-chains")]
    [DataRow("relative-panel-chain-with-horizontally-centered-siblings")]
    [DataRow("relative-panel-chain-with-vertically-centered-siblings")]
    [DataRow("relative-panel-physically-impossible-definitions")]
    [DataRow("access-key-parser-empty")]
    [DataRow("access-key-parser-unicode-case")]
    [DataRow("access-key-parser-invalid-sequences")]
    [DataRow("access-key-parser-invalid-characters")]
    [DataRow("access-key-parser-single-character")]
    [DataRow("access-key-parser-multiple-characters")]
    [DataRow("access-key-parser-east-asian")]
    [DataRow("archived-xbf")]
    [DataRow("embedded-xbf")]
    [DataRow("xaml-literal-compatibility")]
    [DataRow("color-known-names")]
    [DataRow("color-unknown-name")]
    [DataRow("color-trailing-spaces")]
    [DataRow("color-leading-spaces")]
    [DataRow("color-surrounding-spaces")]
    [DataRow("binding-setter-connected-height")]
    [DataRow("binding-setter-reject-brush-string")]
    [DataRow("binding-setter-background-object")]
    [DataRow("binding-setter-thickness")]
    [DataRow("binding-setter-corner-radius")]
    [DataRow("binding-setter-color")]
    [DataRow("binding-setter-typed-object-values")]
    [DataRow("platform-enum-markup")]
    [DataRow("tab-selection")]
    [DataRow("flyout-light-dismiss")]
    [DataRow("navigation-overflow")]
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
    public Task IslandsSample() => Run(@"bin\WinUICppIslands\WinUICppIslands.exe", "--smoke-test");

    [TestMethod, TestCategory("Xaml")]
    [Ignore("VerifyMaxWidthAndMaxHeight is disabled in the archived Grid suite.")]
    public Task GridDefinitionMaximum() => Run(@"candidate\IntegrationTests.exe", "grid-definition-maximum");

    [TestMethod, TestCategory("Xaml")]
    public Task GridArrangeOverrideBeforeMeasure() =>
        Run(@"bin\GridCustomTypesTest\GridCustomTypesTest.exe", "arrange-before-measure");

    [TestMethod, TestCategory("Xaml")]
    public Task GridDefinitionTypeConverter() =>
        Run(@"bin\GridCustomTypesTest\GridCustomTypesTest.exe", "definition-type-converter");

    [TestMethod, TestCategory("Xaml")]
    public Task GridRejectsInvalidDefinitionValues() =>
        Run(@"bin\GridCustomTypesTest\GridCustomTypesTest.exe", "invalid-definitions");

    [TestMethod, TestCategory("Xbf")]
    public Task CompiledOneTimeBinding() => Run(@"bin\XamlCompilerPageTest\XamlCompilerPageTest.exe");

    [TestMethod, TestCategory("Xbf")]
    public async Task DumpIslandXbf()
    {
        var xbf = Path.Combine(Root, @"bin\WinUICppIslands\System\IslandCard.xbf");
        var generator = Path.Combine(Root, @"bin\WinUI.Compiler\x64\GenXbf.dll");
        var output = await Run(@"bin\DumpXbf\DumpXbf.exe", $"\"{xbf}\" --compiler \"{generator}\"");
        StringAssert.Contains(output, "XBF 2.1");
        StringAssert.Contains(output, "Microsoft.UI.Xaml.ResourceDictionary");
        StringAssert.Contains(output, "Microsoft.UI.Xaml.Controls.ScrollViewer");
    }

    [TestMethod, TestCategory("Xbf")]
    [DataRow("SampleWithChecksum", "XBF 2.0", "Microsoft.UI.Xaml.Controls.Canvas")]
    [DataRow("SampleXbf2", "XBF 2.1", "Microsoft.UI.Xaml.Controls.RowDefinition")]
    [DataRow("PageWithConditionalXaml", "XBF 2.1", "Microsoft.UI.Xaml.Markup.IsApiContractPresent")]
    public async Task DumpArchivedXbf(string file, string version, string expectedNode)
    {
        var xbf = Path.Combine(Root, "candidate", "fixtures", file + ".xbf");
        var generator = Path.Combine(Root, @"bin\WinUI.Compiler\x64\GenXbf.dll");
        var output = await Run(@"bin\DumpXbf\DumpXbf.exe", $"\"{xbf}\" --compiler \"{generator}\"");
        StringAssert.StartsWith(output, version);
        StringAssert.Contains(output, expectedNode);
    }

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
