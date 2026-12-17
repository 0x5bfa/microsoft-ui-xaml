// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
using System.Security.Cryptography;
using System.Text.Json;
using System.Xml.Linq;
using Microsoft.VisualStudio.TestTools.UnitTesting;
using WinUI.CodeGen;
using WinUI.Xaml.Compiler;

namespace WinUI.Tests;

[TestClass, TestCategory("CodeGen")]
public sealed class GenerationTests
{
    private static readonly string Candidate = Path.GetFullPath(Path.Combine(AppContext.BaseDirectory, "..", "..", "candidate"));
    private static string Generated(string name) => File.ReadAllText(Path.Combine(Candidate, "mux", name));

    private static void VerifyServers(string[] factories)
    {
        var deployment = XDocument.Parse(Generated("Microsoft.UI.Xaml.manifest"));
        XNamespace assembly = "urn:schemas-microsoft-com:asm.v1";
        XNamespace winrt = "urn:schemas-microsoft-com:winrt.v1";
        var entries = deployment.Root!.Elements(assembly + "file")
            .SelectMany(file => file.Elements(winrt + "activatableClass").Select(c =>
                (Name: c.Attribute("name")!.Value, Dll: file.Attribute("name")!.Value, Model: c.Attribute("threadingModel")!.Value)))
            .ToArray();
        CollectionAssert.AllItemsAreUnique(entries.Select(e => e.Name).ToArray());
        CollectionAssert.AreEquivalent(factories, entries.Where(e => e.Dll == "Microsoft.UI.Xaml.dll").Select(e => e.Name).ToArray());
        var external = entries.Where(e => e.Dll != "Microsoft.UI.Xaml.dll").ToArray();
        Assert.AreEqual(16, external.Length);
        Assert.IsTrue(external.All(e => e.Dll == "Microsoft.UI.Xaml.Controls.Charts.dll" &&
            (e.Name.StartsWith("Microsoft.UI.Xaml.Controls.Charts.", StringComparison.Ordinal) ||
             e.Name == "Microsoft.UI.Xaml.XamlTypeInfo.XamlControlsChartsXamlMetaDataProvider")));

        XNamespace appx = "http://schemas.microsoft.com/appx/manifest/foundation/windows10";
        var package = XDocument.Parse(Generated("Microsoft.UI.Xaml.registrations.xml"));
        var servers = package.Descendants(appx + "InProcessServer")
            .SelectMany(server => server.Elements(appx + "ActivatableClass").Select(c =>
                (c.Attribute("ActivatableClassId")!.Value, server.Element(appx + "Path")!.Value,
                    c.Attribute("ThreadingModel")!.Value))).ToArray();
        CollectionAssert.AreEquivalent(entries, servers);
        var metadata = XDocument.Parse(Generated("Microsoft.UI.Xaml.props"));
        var classes = metadata.Descendants("WinUIRuntimeClass").Select(c =>
            (c.Attribute("Include")!.Value, c.Attribute("ImplementationDll")!.Value, c.Attribute("ThreadingModel")!.Value)).ToArray();
        CollectionAssert.AreEquivalent(entries, classes);
    }

    [TestMethod]
    public void ManagedIndexes()
    {
        Assert.AreEqual(540, (int)XbfTypeIndex.Id("Button"));
        Assert.AreEqual("Button", XbfTypeIndex.Name(540));
        Assert.AreEqual(0, (int)XbfTypeIndex.Id("DataPackage_Deleted0"));
        Assert.IsNull(XbfTypeIndex.Name(15));
        Assert.AreEqual(1156, (int)XbfPropertyIndex.Id("Button_Flyout"));
        Assert.AreEqual("Button_Flyout", XbfPropertyIndex.Name(1156));
        Assert.IsNull(XbfPropertyIndex.Name(ushort.MaxValue));
        Assert.AreEqual(23, (int)StableEventIndex.Id("UIElement_KeyDown"));
        Assert.IsNull(StableEventIndex.Name(95));
        Assert.AreEqual(0, (int)StableEventIndex.Id("CommandBase_CanExecuteChanged_Deleted0"));
        Assert.IsNull(StableEtwMethodIndex.Name(130));
        Assert.AreEqual("VisualStateManager_GoToState", StableEtwMethodIndex.Name(131));
    }

    [TestMethod]
    public void ChannelSpecificMembers()
    {
        const string methods = "Common @preview CustomSort Refresh";
        CollectionAssert.AreEqual(new[] { "Common" }, WinUI.CodeGen.Candidate.Methods(methods, false));
        CollectionAssert.AreEqual(new[] { "Common", "CustomSort", "Refresh" }, WinUI.CodeGen.Candidate.Methods(methods, true));
        Assert.AreEqual(0, WinUI.CodeGen.Candidate.Methods("@preview Refresh", false).Length);
        foreach (var invalid in new[] { "Refresh @preview", "@preview A @preview B", "@auto @preview A" })
            Assert.ThrowsExactly<InvalidDataException>(() => WinUI.CodeGen.Candidate.Methods(invalid, true));
    }

    [TestMethod]
    public void NativeDescriptors()
    {
        StringAssert.Contains(Generated("Controls.Button.mux.g.h"),
            """L"Microsoft.UI.Xaml.Controls.Button", L"Flyout", 540, 1156, true, false, true""");
        var factories = XDocument.Parse(Generated("WinUI.manifest"))
            .Descendants(XName.Get("activatableClass", "urn:schemas-microsoft-com:winrt.v1"))
            .Select(entry => entry.Attribute("name")!.Value).ToArray();
        CollectionAssert.AllItemsAreUnique(factories);
        VerifyServers(factories);
        // Feature-gated classes can be declared in the projection while their
        // factory interfaces and optimized constructors are silently omitted.
        string Projection(string file) => File.ReadAllText(Path.Combine(Candidate, "gen", file));
        StringAssert.Contains(Projection("PanelEx.g.cpp"), "PanelEx::PanelEx()");
        foreach (string name in new[] { "PanelEx", "FrameworkElementEx", "Controls.CommandingContainer" })
        {
            string header = Projection(name + ".g.h");
            string leaf = name.Split('.')[^1];
            StringAssert.Contains(header, $"I{leaf}Factory");
            StringAssert.Contains(header, $"I{leaf}Statics");
        }
        CollectionAssert.Contains(factories, "Microsoft.UI.Xaml.Controls.Button");
        CollectionAssert.Contains(factories, "Microsoft.UI.Xaml.Controls.NavigationView");
        var module = Generated("WinUI.module.g.h");
        Assert.IsFalse(module.Contains(".g.cpp\"", StringComparison.Ordinal));
        var units = Enumerable.Range(0, 8).Select(i => Generated($"WinUI.factories.{i}.g.cpp")).ToArray();
        foreach (var unit in units)
        {
            StringAssert.StartsWith(unit, "#include \"Runtime.h\"");
            Assert.IsFalse(unit.Contains("WinUI.types.g.h", StringComparison.Ordinal));
        }
        var fragmentNames = File.ReadLines(Path.Combine(Candidate, "mux", "WinUI.outputs"))
            .Where(name => name.EndsWith(".factory.g.inl", StringComparison.Ordinal));
        var implementations = string.Concat(units) + string.Concat(fragmentNames.Select(Generated));
        var functions = System.Text.RegularExpressions.Regex.Matches(implementations, @"IActivationFactory create_(\w+)\(\)")
            .Select(m => m.Groups[1].Value).ToArray();
        CollectionAssert.AreEquivalent(factories.Select(name => name.Replace('.', '_')).ToArray(), functions);
        var derived = Generated("Automation.Peers.PivotItemDataAutomationPeer.mux.g.h");
        StringAssert.Contains(derived, "implementation::ItemAutomationPeer");
        StringAssert.Contains(derived, "ISelectionItemProvider");
        StringAssert.Contains(derived, "IScrollItemProvider");
        Assert.IsFalse(derived.Contains("IVirtualizedItemProvider", StringComparison.Ordinal));
        StringAssert.Contains(Generated("Controls.UniformGridLayout.mux.g.h"), "winrt::box_value(std::int32_t(-1))");
        var trace = Generated("WinUI.trace.g.h");
        StringAssert.Contains(trace, "UIElement_KeyDown = 23,");
        StringAssert.Contains(trace, "VisualStateManager_GoToState = 131,");
        Assert.IsFalse(trace.Contains("_Deleted", StringComparison.Ordinal));
        var events = Generated("UIElement.mux.g.h");
        StringAssert.Contains(events, "owner->interaction_handlers(PointerPressedEvent())");
        StringAssert.Contains(events, "IInteractionBaseOverrides>().OnPointerPressed(owner->self(),");
        StringAssert.Contains(events, """event_id<winrt::Microsoft::UI::Xaml::Input::KeyEventHandler>(L"Microsoft.UI.Xaml.UIElement.KeyDown")""");
        StringAssert.Contains(events, """event_id<winrt::Microsoft::UI::Xaml::Input::PointerEventHandler>(L"Microsoft.UI.Xaml.UIElement.PointerWheelChanged")""");
        StringAssert.DoesNotMatch(events, new System.Text.RegularExpressions.Regex(@"RoutedEvent \w+Event\(\) \{ throw"));

        var types = Generated("WinUI.xbf.g.inl");
        StringAssert.Contains(types, "case 442: return construct<winrt::Microsoft::UI::Xaml::Controls::Grid>();");
        StringAssert.Contains(types, "case 540: return construct<winrt::Microsoft::UI::Xaml::Controls::Button>();");
        StringAssert.Contains(Generated("Controls.Button.mux.g.h"),
            "#include \"xaml/Microsoft.UI.Xaml.Controls.Primitives/ButtonBase/ButtonBase.h\"");
        StringAssert.Contains(implementations,
            "#include \"xaml/Microsoft.UI.Xaml.Controls/NavigationView/NavigationViewItemInvokedEventArgs.h\"");
        var ambient = Generated("Microsoft.UI.Private.Media.XamlAmbientLight.mux.g.h");
        StringAssert.Contains(ambient, "winrt::Windows::UI::Color{ 255, 255, 255, 255 }");
        StringAssert.Contains(ambient, "winrt::Microsoft::UI::Private::Media::implementation");
        var treeItem = Generated("Controls.TreeViewItem.mux.g.h");
        StringAssert.Contains(treeItem, "winrt::hstring(L\"\\xE76C\")");
        StringAssert.Contains(treeItem, "winrt::hstring(L\"\\xE70D\")");
        var radial = Generated("Media.RadialGradientBrush.mux.g.h");
        StringAssert.Contains(radial, "winrt::box_value(winrt::Windows::Foundation::Point{ float(0.5), float(0.5) })");
        StringAssert.Contains(radial, "winrt::box_value(winrt::Microsoft::UI::Composition::CompositionColorSpace::Auto)");
        StringAssert.Contains(Generated("Controls.Primitives.ScrollPresenter.mux.g.h"), "static_cast<double>(D::DefaultHorizontalAnchorRatio())");
        var number = Generated("Controls.NumberBox.mux.g.h");
        StringAssert.Contains(number, "winrt::box_value(std::numeric_limits<double>::max())");
        StringAssert.Contains(number, "winrt::box_value(-std::numeric_limits<double>::max())");
        StringAssert.Contains(number, "winrt::box_value(std::numeric_limits<double>::quiet_NaN())");
        StringAssert.Contains(Generated("Controls.TextBox.mux.g.h"),
            "implementation::TextBoxT<D, winrt::Microsoft::UI::Xaml::Controls::implementation::Control, I...>");
        if (factories.Contains("Microsoft.UI.Xaml.Controls.Primitives.ColorSpectrum"))
            StringAssert.Contains(Generated("Controls.Primitives.ColorSpectrum.mux.g.h"),
                "Numerics::float4{ float(0), float(0), float(1), float(1) }");
        CollectionAssert.Contains(factories, "Microsoft.UI.Xaml.Media.Animation.Transition");
        StringAssert.Contains(Generated("Controls.Primitives.CornerRadiusToThicknessConverter.mux.g.h"),
            "winrt::box_value(double(float(1)))");
        if (factories.Contains("Microsoft.UI.Xaml.Controls.WebView2"))
            StringAssert.Contains(Generated("Controls.WebView2.mux.g.h"), "D::DefaultDefaultBackgroundColor()");
        var symbols = Generated("WinUI.states.g.inl");
        StringAssert.Contains(symbols, "NullExtension = 239;");
        StringAssert.Contains(symbols, "Binding_Path = 493;");
        StringAssert.Contains(symbols, "CustomResource = 193;");
        StringAssert.Contains(symbols, "CustomResource_ResourceKey = 360;");
        StringAssert.Contains(Generated("WinUI.enumTypes.g.h"), "#include <winrt/Microsoft.UI.Xaml.Media.h>");
        StringAssert.Contains(Generated("WinUI.enumTypes.g.h"), "#include <winrt/Windows.UI.Text.h>");
        StringAssert.Contains(Generated("WinUI.enums.g.inl"),
            "case 616: return box_value(static_cast<winrt::Windows::UI::Text::FontStyle>(value));");
        StringAssert.Contains(Generated("WinUI.names.g.inl"),
            """case 687: return L"Windows.System.VirtualKeyModifiers";""");
        var metadata = Generated("WinUI.metadata.g.inl");
        StringAssert.Contains(metadata, """{ L"Windows.UI.Text.FontStretch", L"Expanded", 7u,""");
        StringAssert.Contains(metadata, """{ L"Windows.System.VirtualKeyModifiers", true,""");
        if (factories.Contains("Microsoft.UI.Xaml.Controls.InputValidationError"))
        {
            var descriptors = Generated("WinUI.types.g.h");
            foreach (var owner in new[] { "TextBox", "PasswordBox", "ComboBox", "AutoSuggestBox", "RichEditBox" })
            {
                foreach (var property in new[] { "ErrorTemplate", "HasValidationErrors", "InputValidationKind",
                    "InputValidationMode", "ValidationCommand", "ValidationContext", "ValidationErrors" })
                {
                    var descriptor = $"&winrt::Microsoft::UI::Xaml::Controls::implementation::{owner}::{property}Descriptor,";
                    StringAssert.Contains(descriptors, descriptor);
                    StringAssert.Contains(metadata, descriptor);
                }
                StringAssert.Contains(metadata, $"L\"Microsoft.UI.Xaml.Controls.{owner}\", L\"ValidationErrors\", L\"Windows.Foundation.Collections.IObservableVector`1<Object>\"");
            }
        }
        StringAssert.Contains(metadata, "L\"Microsoft.UI.Xaml.Media.AlignmentX\", L\"Center\", 1u, &box_enum<winrt::Microsoft::UI::Xaml::Media::AlignmentX>");
        StringAssert.Contains(metadata, "&append<winrt::Windows::Foundation::Collections::IVector<winrt::Microsoft::UI::Xaml::UIElement>>");
        StringAssert.Contains(metadata, "L\"Microsoft.UI.Xaml.Controls.Border\", L\"Microsoft.UI.Xaml.FrameworkElement\", L\"Child\"");
        StringAssert.Contains(metadata, "L\"Microsoft.UI.Xaml.Controls.Button\", L\"Flyout\", L\"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase\"");
        StringAssert.Contains(metadata, "owner.as<winrt::Microsoft::UI::Xaml::Controls::Border>().Child(");
        StringAssert.Contains(Generated("WinUI.scalars.g.inl"), "return scalar<xaml::Media::PathGeometry>(value);");
        var conversions = Generated("WinUI.conversions.g.inl");
        StringAssert.Contains(conversions, "scalar<winrt::Microsoft::UI::Xaml::Media::Geometry>");
        if (factories.Contains("Microsoft.UI.Xaml.Controls.MediaPlayerElement"))
            StringAssert.Contains(conversions, "case 1859: return scalar<winrt::Windows::Media::Playback::IMediaPlaybackSource>(value, previous);");
        var collections = Generated("WinUI.collections.g.inl");
        StringAssert.Contains(collections, "case 2037: return owner.as<winrt::Microsoft::UI::Xaml::IFrameworkElementExProtected>().Children();");
        StringAssert.Contains(collections, "case 880: return owner.as<winrt::Microsoft::UI::Xaml::Controls::ItemsControl>().GroupStyle();");
        StringAssert.Contains(collections, "case 887: return owner.as<winrt::Microsoft::UI::Xaml::Controls::ItemsControl>().Items();");
        StringAssert.Contains(collections, "case 648: return owner.as<winrt::Microsoft::UI::Xaml::Controls::Panel>().Children();");
        StringAssert.Contains(collections, "case 404: return owner.as<winrt::Microsoft::UI::Xaml::FrameworkElement>().Resources();");
        StringAssert.Contains(Generated("WinUI.typeSetters.g.inl"), "case 359: owner.as<winrt::Microsoft::UI::Xaml::Controls::ControlTemplate>().TargetType(value);");
        var setters = Generated("WinUI.objectSetters.g.inl");
        StringAssert.Contains(setters, "case 506: owner.as<winrt::Microsoft::UI::Xaml::Controls::Border>().Child(");
        Assert.IsFalse(setters.Contains("BorderBrushProtected", StringComparison.Ordinal));
    }

    private static string[] Snapshot(string folder, bool times = false) =>
        Directory.GetFiles(folder).Order(StringComparer.Ordinal)
            .Select(path => Path.GetFileName(path) + " " + (times
                ? File.GetLastWriteTimeUtc(path).Ticks.ToString()
                : Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(path))))).ToArray();

    [TestMethod]
    public void IncrementalGeneration()
    {
        using var run = new Generation();
        var input = run.Input;
        var preview = input.Metadata.Any(path =>
            Path.GetFileName(path) == "Microsoft.UI.Xaml.Controls.Tabular.g.winmd");
        Assert.AreEqual(preview, input.Components.Any(c => c.Name == "Microsoft.UI.Xaml.Controls.Tabular.TableView"));
        Assert.IsTrue(input.Components.Any(c => c.Name == "Microsoft.UI.Xaml.Controls.SelectTemplateEventArgs"));
        Assert.IsTrue(input.Components.Any(c => c.Name == "Microsoft.UI.Xaml.Data.SortDescription"));
        run.Generate(input);
        if (preview)
        {
            var gripper = Generated("Microsoft.UI.Private.Controls.ResizeGripper.mux.g.h");
            StringAssert.Contains(gripper, "D::DefaultKeyboardIncrement()");
            StringAssert.Contains(gripper, "winrt::Microsoft::UI::Private::Controls::implementation");
            var pool = Generated("Controls.RecyclePool.mux.g.h");
            StringAssert.Contains(pool, "implementation::RecyclePoolT<D, I...>");
            StringAssert.Contains(pool, "PoolInstanceDescriptor");
        }
        var files = Snapshot(input.Output);
        CollectionAssert.AreEqual(Snapshot(Path.Combine(Candidate, "mux")), files);
        var identifiers = Generated("Automation.ExpandCollapsePatternIdentifiers.automation.g.inl") +
            Generated("Automation.TransformPattern2Identifiers.automation.g.inl");
        StringAssert.Contains(identifiers, "UIA_ExpandCollapseExpandCollapseStatePropertyId");
        StringAssert.Contains(identifiers, "UIA_Transform2ZoomMaximumPropertyId");
        var projections = Generated("WinUI.projections.g.h");
        StringAssert.Contains(projections, "#include <winrt/Microsoft.UI.Xaml.Controls.h>");
        Assert.IsFalse(projections.Contains(".mux.", StringComparison.Ordinal));
        foreach (var component in input.Components.Where(c => c.Implemented?.FirstOrDefault() == "@auto"))
        {
            var name = component.Name.Split('.')[^1];
            var stem = component.Name.StartsWith(input.Prefix + ".", StringComparison.Ordinal)
                ? component.Name[(input.Prefix.Length + 1)..] : component.Name;
            StringAssert.Contains(Generated(stem + ".mux.g.h"), $"struct {name} : generated::{name}T<{name}>");
        }
        var times = Snapshot(input.Output, times: true);
        run.Generate(input);
        CollectionAssert.AreEqual(times, Snapshot(input.Output, times: true));
        run.Generate(input with { Components = input.Components.Where(c => c.Name != "Microsoft.UI.Xaml.Controls.NavigationView").ToArray() });
        Assert.IsFalse(File.Exists(Path.Combine(input.Output, "Controls.NavigationView.mux.g.h")));
        run.Generate(input);
        CollectionAssert.AreEqual(files, Snapshot(input.Output));
    }

    [TestMethod]
    public void InvalidInputsAreAtomic()
    {
        using var run = new Generation();
        var input = run.Input;
        var preview = input.Metadata.Any(path =>
            Path.GetFileName(path) == "Microsoft.UI.Xaml.Controls.Tabular.g.winmd");
        Assert.AreEqual(preview, input.Components.Any(c => c.Name == "Microsoft.UI.Xaml.Controls.Tabular.TableView"));
        Assert.IsTrue(input.Components.Any(c => c.Name == "Microsoft.UI.Xaml.Controls.SelectTemplateEventArgs"));
        Assert.IsTrue(input.Components.Any(c => c.Name == "Microsoft.UI.Xaml.Data.SortDescription"));
        run.Generate(input);
        if (preview)
        {
            var gripper = Generated("Microsoft.UI.Private.Controls.ResizeGripper.mux.g.h");
            StringAssert.Contains(gripper, "D::DefaultKeyboardIncrement()");
            StringAssert.Contains(gripper, "winrt::Microsoft::UI::Private::Controls::implementation");
            var pool = Generated("Controls.RecyclePool.mux.g.h");
            StringAssert.Contains(pool, "implementation::RecyclePoolT<D, I...>");
            StringAssert.Contains(pool, "PoolInstanceDescriptor");
        }
        var files = Snapshot(input.Output);
        void Reject(GenerationInput invalid, string expected)
        {
            var error = Assert.ThrowsExactly<InvalidDataException>(() => run.Generate(invalid));
            StringAssert.Contains(error.Message, expected);
            CollectionAssert.AreEqual(files, Snapshot(input.Output));
        }

        Reject(input with { Components = input.Components.Select(c => c.Name == "Microsoft.UI.Xaml.FrameworkElement" ?
            c with { Implemented = ["@auto"] } : c).ToArray() }, "@auto cannot implement");
        var components = (Component[])input.Components.Clone();
        int grid = Array.FindIndex(components, c => c.Name == "Microsoft.UI.Xaml.Controls.Grid");
        components[grid] = components[grid] with { Implemented = [..components[grid].Implemented!, "UnrecognizedGridMember"] };
        Reject(input with { Components = components }, "no matching method UnrecognizedGridMember");

        components[grid] = input.Components[grid] with { PropertyInterfaces = ["Unknown.PropertyContract"] };
        Reject(input with { Components = components }, "Missing property interface");
        var pairs = (MetadataPair[])input.Pairs.Clone();
        var original = pairs[0];
        pairs[0] = original with { Contract = original.Authoring };
        Reject(input with { Pairs = pairs }, "Unexpected authoring type");
        pairs[0] = original with { Authoring = pairs[1].Authoring };
        Reject(input with { Pairs = pairs }, "Authoring changes the public contract");
        // Keep a real gap in the negative fixture even after every selected member has been ported.
        components[grid] = input.Components[grid] with
        {
            Implemented = input.Components[grid].Implemented!.Where(name => name != "RowDefinitions").ToArray()
        };
        Reject(input with { Components = components }, "No implementation for");

        var copy = input with { Tables = run.Directory };
        foreach (var path in Directory.GetFiles(input.Tables, "*.csv"))
            File.Copy(path, Path.Combine(copy.Tables, Path.GetFileName(path)));
        var methods = Path.Combine(copy.Tables, "StableEtwMethodIndexes.csv");
        var originalMethods = File.ReadAllText(methods);
        File.WriteAllText(methods, originalMethods.Replace("VisualStateManager_GoToState,VisualStateManager_GoToState,131",
            "Reused,Reused,130\nVisualStateManager_GoToState,VisualStateManager_GoToState,131"));
        Reject(copy, "Invalid ETW method entry");
        File.WriteAllText(methods, originalMethods);
        var events = Path.Combine(copy.Tables, "StableEventIndexes.csv");
        var originalEvents = File.ReadAllText(events);
        File.WriteAllText(events, originalEvents.Replace("UnknownType_UnknownEvent,95", "Reused,95"));
        Reject(copy, "Invalid Event entry");
        File.WriteAllText(events, originalEvents);
        var table = Path.Combine(copy.Tables, "StableXbfPropertyIndexes.csv");
        File.AppendAllText(table, "Button_Flyout,Button_Flyout,1156\n");
        Reject(copy, "Invalid XBF Property entry");
        File.WriteAllText(table, "");
        Reject(copy, "Missing XBF Property sentinel");
    }

    private sealed class Generation : IDisposable
    {
        public string Directory { get; } = System.IO.Directory.CreateTempSubdirectory("WinUI.CodeGen-").FullName;
        public GenerationInput Input => JsonSerializer.Deserialize<GenerationInput>(
            File.ReadAllText(Path.Combine(Candidate, "config.json")))! with { Output = Path.Combine(Directory, "generated") };

        public void Generate(GenerationInput input)
        {
            string path = Path.Combine(Directory, "config.json");
            File.WriteAllText(path, JsonSerializer.Serialize(input));
            Generator.Run(path);
        }

        public void Dispose() => System.IO.Directory.Delete(Directory, recursive: true);
    }
}
