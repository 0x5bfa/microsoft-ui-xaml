// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Security.Cryptography;
using System.Text;
using System.Xml.Linq;
using WinUI.CodeGen;

try
{
    switch (args)
    {
        case ["tests", var trx]:
            CheckRun(trx);
            break;
        case ["record" or "compare", var build, var list, .. var reference] when reference.Length <= 1:
            var results = Entries(Path.GetFullPath(build), reference.SingleOrDefault()).Order(StringComparer.Ordinal).ToArray();
            if (args[0] == "record") File.WriteAllLines(list, results);
            else Verify(File.ReadAllLines(list), results);
            Console.WriteLine($"Verified {results.Length} outputs in {build}.");
            break;
        default:
            throw new ArgumentException("Expected tests <trx> or record|compare <build> <list> [reference].");
    }
    return 0;
}
catch (Exception error)
{
    Console.Error.WriteLine(error.Message);
    return 1;
}

static void Verify(IEnumerable<string> expected, IEnumerable<string> actual)
{
    var left = expected.Order(StringComparer.Ordinal).ToArray();
    var right = actual.Order(StringComparer.Ordinal).ToArray();
    if (left.SequenceEqual(right)) return;
    var missing = left.Except(right).Take(10);
    var extra = right.Except(left).Take(10);
    throw new InvalidDataException($"Expected {left.Length} entries, got {right.Length}. " +
        $"Missing [{string.Join(", ", missing)}]. Unexpected [{string.Join(", ", extra)}].");
}

static void CheckRun(string trx)
{
    // Discovery by both runners can miss the same case. Keep this list independent.
    var expected = new List<string>
    {
        "GridArrangeOverrideBeforeMeasure", "GridDefinitionTypeConverter", "GridRejectsInvalidDefinitionValues", "GridDefinitionMaximum",
        "Sample", "IslandsSample", "CompiledOneTimeBinding", "DumpIslandXbf", "ManagedIndexes", "ChannelSpecificMembers", "NativeDescriptors", "IncrementalGeneration", "InvalidInputsAreAtomic"
    };
    foreach (var name in new[] { "values", "appbar-button-properties", "factories", "ownership", "brushes", "tracker", "deferred" })
        expected.Add($"Core (\"{name}\")");
    foreach (var name in new[] { "values", "layout", "input", "automation", "controls", "roots", "path-fixture",
        "border-activate", "border-position-child",
        "canvas-activate", "canvas-tree-lifetime", "canvas-place-elements",
        "bitmap-icon-activate", "bitmap-icon-tree-lifetime", "bitmap-icon-properties",
        "appbar-element-container-activate", "appbar-element-container-tree-lifetime",
        "appbar-element-container-string-content", "appbar-element-container-element-content",
        "user-control-activate", "user-control-tree-lifetime", "user-control-content", "user-control-loading",
        "content-presenter-activate", "content-presenter-tree-lifetime", "content-presenter-defaults",
        "content-presenter-content", "content-presenter-content-template", "content-presenter-change-template",
        "content-presenter-template-selector", "content-presenter-transitions", "content-presenter-kerning",
        "content-presenter-text-properties", "content-presenter-border-chrome",
        "stack-panel-items-horizontal", "stack-panel-items-vertical", "stack-panel-variable-items-horizontal",
        "stack-panel-variable-items-vertical", "stack-panel-orientation-change", "stack-panel-auto-size",
        "stack-panel-min-size", "stack-panel-max-size", "stack-panel-snap-points",
        "stack-panel-insertion-vertical", "stack-panel-insertion-horizontal", "stack-panel-dependency-properties",
        "stack-panel-spacing", "stack-panel-border-chrome", "stack-panel-content-clipping", "stack-panel-automation-bounds",
        "stack-panel-load-more-vertical", "stack-panel-load-more-horizontal",
        "stack-panel-edge-load-vertical", "stack-panel-edge-load-horizontal", "stack-panel-list-reorder",
        "grid-definition-minimum", "grid-row-and-column-lengths", "grid-pixel-priority",
        "grid-auto-priority", "grid-negative-pixel-size", "grid-zero-dimensions",
        "grid-pixel-dimensions", "grid-pixel-rounding", "grid-equal-star-sizes",
        "grid-negative-star-weight", "grid-zero-star-weight", "grid-empty-auto-cell",
        "grid-proportional-star-sizes", "grid-column-span-scroll-viewport", "grid-negative-span",
        "grid-zero-span", "grid-partial-span", "grid-full-span",
        "grid-span-beyond-definitions", "grid-definition-content-property",
        "grid-layout-reattachment", "grid-minimum-definition-range", "grid-simple-border-chrome",
        "grid-complex-border-chrome", "grid-spacing", "grid-spacing-with-spans",
        "nested-style-fixture", "hit-test-fixture", "easing-samples", "archived-xbf", "embedded-xbf", "xaml-literal-compatibility",
        "platform-enum-markup", "tab-selection", "flyout-light-dismiss", "navigation-overflow",
        "color-known-names", "color-unknown-name", "color-trailing-spaces", "color-leading-spaces", "color-surrounding-spaces",
        "binding-setter-connected-height", "binding-setter-reject-brush-string", "binding-setter-background-object",
        "binding-setter-thickness", "binding-setter-corner-radius", "binding-setter-color", "binding-setter-typed-object-values",
        "easing-BackEase", "easing-BounceEase", "easing-CircleEase", "easing-CubicEase", "easing-ElasticEase",
        "easing-ExponentialEase", "easing-PowerEase", "easing-QuadraticEase", "easing-QuarticEase",
        "easing-QuinticEase", "easing-SineEase",
        "visual-transition-empty", "visual-transition-default-group", "visual-transition-to-only", "visual-transition-from-only",
        "visual-transition-both", "visual-transition-exclusion", "visual-transition-group-fallback", "visual-transition-scoring",
        "adaptive-qualifier-shared-context", "adaptive-qualifier-min-width", "adaptive-qualifier-min-height", "adaptive-qualifier-width-height",
        "focus-selection-interaction", "focus-selection-navigation-direction", "focus-selection-keyboard-arrows",
        "focus-selection-directional-candidate", "focus-selection-no-candidate", "focus-selection-inherited-mode",
        "focus-selection-disabled-mode", "focus-selection-non-visual",
        "text-highlight-non-overlapped", "text-highlight-overlap-next-partial",
        "text-highlight-overlap-prev-partial", "text-highlight-overlap-next-full",
        "text-highlight-overlap-equal-full", "text-highlight-overlap-equal-partial",
        "text-highlight-overlap-equal-multiple", "text-highlight-overlap-inner",
        "text-highlight-overlap1", "text-highlight-overlap-multiple",
        "relative-panel-horizontal-dependency-resolution", "relative-panel-vertical-dependency-resolution",
        "relative-panel-downward-precedence", "relative-panel-upward-precedence",
        "relative-panel-rightward-precedence", "relative-panel-leftward-precedence",
        "relative-panel-vertically-floating-and-overlapping", "relative-panel-horizontally-floating-and-overlapping",
        "relative-panel-above-and-out-of-panel", "relative-panel-below-and-out-of-panel",
        "relative-panel-left-and-out-of-panel", "relative-panel-right-and-out-of-panel",
        "relative-panel-vertical-multi-directional-leaf", "relative-panel-horizontal-multi-directional-leaf",
        "relative-panel-above-vertically-centered-root", "relative-panel-below-vertically-centered-root",
        "relative-panel-left-of-horizontally-centered-root", "relative-panel-right-of-horizontally-centered-root",
        "relative-panel-vertically-centered-chains", "relative-panel-horizontally-centered-chains",
        "relative-panel-simultaneous-top-and-bottom-alignment", "relative-panel-simultaneous-left-and-right-alignment",
        "relative-panel-simultaneous-top-and-bottom-alignment-to-chains", "relative-panel-simultaneous-left-and-right-alignment-to-chains",
        "relative-panel-chain-with-horizontally-centered-siblings", "relative-panel-chain-with-vertically-centered-siblings",
        "relative-panel-physically-impossible-definitions",
        "access-key-parser-empty", "access-key-parser-unicode-case", "access-key-parser-invalid-sequences",
        "access-key-parser-invalid-characters", "access-key-parser-single-character", "access-key-parser-multiple-characters",
        "access-key-parser-east-asian" })
        expected.Add($"Integration (\"{name}\")");
    expected.Add("DumpArchivedXbf (\"SampleWithChecksum\",\"XBF 2.0\",\"Microsoft.UI.Xaml.Controls.Canvas\")");
    expected.Add("DumpArchivedXbf (\"SampleXbf2\",\"XBF 2.1\",\"Microsoft.UI.Xaml.Controls.RowDefinition\")");
    expected.Add("DumpArchivedXbf (\"PageWithConditionalXaml\",\"XBF 2.1\",\"Microsoft.UI.Xaml.Markup.IsApiContractPresent\")");
    foreach (var client in new[] { "LifetimeTests", "LegacyTests" })
        foreach (var mode in new[] { "managed", "native", "derived" })
            foreach (var owner in new[] { "managed", "native" })
                expected.Add($"Lifetime (\"{client}\",\"{mode}\",\"{owner}\")");

    var run = XDocument.Load(trx).Root!;
    var ns = run.Name.Namespace;
    var results = run.Element(ns + "Results")!.Elements(ns + "UnitTestResult").ToArray();
    Verify(expected, results.Select(test => test.Attribute("testName")!.Value));
    foreach (var test in results)
    {
        string? name = (string?)test.Attribute("testName");
        // Preserve the explicit Ignore from the archived Grid integration suite.
        string expectedOutcome = name == "GridDefinitionMaximum" ? "NotExecuted" : "Passed";
        if ((string?)test.Attribute("outcome") != expectedOutcome)
            throw new InvalidDataException($"Unexpected outcome for {name} in {trx}. Expected {expectedOutcome}.");
    }
    Console.WriteLine($"Verified the outcomes of all {results.Length} expected tests in {trx}.");
}

static string Surface(IEnumerable<string> rows)
{
    using var digest = IncrementalHash.CreateHash(HashAlgorithmName.SHA256);
    int count = 0;
    foreach (string row in rows)
    {
        digest.AppendData(Encoding.UTF8.GetBytes(row + Environment.NewLine));
        count++;
    }
    if (count == 0) throw new InvalidDataException("Empty contract.");
    return Convert.ToHexString(digest.GetHashAndReset());
}

static string Metadata(string file)
{
    using var source = new Winmd(file);
    return Surface(Contract.Describe(source));
}

static IEnumerable<string> Entries(string root, string? reference)
{
    foreach (string path in new[]
    {
        @"candidate\CandidateTests.exe", @"candidate\IntegrationTests.exe", @"bin\WinUI.Compiler\XamlCompiler.exe",
        @"bin\GridCustomTypesTest\GridCustomTypesTest.exe", @"bin\GridCustomTypesTest\CustomPage.xbf",
        @"bin\XamlCompilerPageTest\XamlCompilerPageTest.exe", @"bin\XamlCompilerPageTest\XamlCompilerPage.xbf",
        @"bin\Candidate\Candidate.exe", @"bin\WinUI.Tests\WinUI.Tests.dll", @"bin\LifetimeTests\LifetimeTests.exe",
        @"bin\LegacyTests\LegacyTests.exe", @"bin\Projection\Microsoft.WinUI.dll", @"client\app\IslandApp.exe", @"client\app\LegacyApp.exe"
    })
    {
        if (!File.Exists(Path.Combine(root, path))) throw new FileNotFoundException($"Missing {path}");
        yield return path;
    }

    foreach (string dll in new[] { "WinUI.Candidate.dll", "WinUI.TestHost.dll" })
        yield return $"{dll} {Surface(Exports.Describe(Path.Combine(root, "candidate", dll)))}";
    foreach (string set in new[] { "core", "public", "internal" })
    {
        string[] files = Directory.GetFiles(Path.Combine(root, "metadata", set), "*.winmd");
        if (files.Length != (set == "core" ? 5 : 6)) throw new InvalidDataException($"Unexpected {set} WinMD inventory.");
        foreach (string file in files)
        {
            string name = Path.GetFileName(file);
            string digest = Metadata(file);
            if (reference != null && set != "core" &&
                digest != Metadata(Path.Combine(reference, set == "internal" ? "private" : "public", name)))
                throw new InvalidDataException($"Changed contract in {file}");
            yield return $@"{set}\{name} {digest}";
        }
    }

    foreach (string relative in new[]
    {
        @"candidate\mux", @"candidate\gen", @"candidate\deps", @"candidate\stubs",
        @"obj\Projection\Generated Files\CsWinRT", @"bin\WinUI.Compiler\x64\GenXbf.dll",
        @"bin\Candidate\System\ThemeResources.xbf", @"client\app\View.xbf", @"client\app\Scene.xbf", @"client\app\Custom.xbf"
    })
    {
        var path = Path.Combine(root, relative);
        string[] files = File.Exists(path) ? [path] : Directory.GetFiles(path, "*", SearchOption.AllDirectories);
        if (files.Length == 0) throw new InvalidDataException($"No outputs at {path}.");
        foreach (var file in files)
        {
            using var stream = File.OpenRead(file);
            yield return $"{Path.GetRelativePath(root, file)} {Convert.ToHexString(SHA256.HashData(stream))}";
        }
    }
}
