// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#define NOMINMAX
#include <windows.h>
#include <activation.h>
#include <roapi.h>
#include <winstring.h>
#undef GetCurrentTime
#include <winrt/Windows.ApplicationModel.Activation.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.Numerics.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.UI.h>
#include <winrt/Microsoft.UI.Interop.h>
#include <winrt/Microsoft.UI.Composition.h>
#include <winrt/Microsoft.UI.Content.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Hosting.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Charts.h>
#ifdef MUX_PRERELEASE
#include <winrt/Microsoft.UI.Xaml.Controls.Tabular.h>
#endif
#include <winrt/Microsoft.UI.Xaml.Data.h>
#include <winrt/Microsoft.UI.Xaml.Input.h>
#include <winrt/Windows.System.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Automation.h>
#include "../../AutomationClient.h"
#include "WindowPixels.h"
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Microsoft.UI.Xaml.Media.Imaging.h>
#include <winrt/Microsoft.UI.Xaml.Markup.h>
#include <winrt/Microsoft.UI.Xaml.XamlTypeInfo.h>
#include <winrt/Windows.UI.Xaml.Interop.h>
#include <thread>
#include <atomic>
#include <cstdio>
#include "DeploymentComponents.h"

using namespace winrt;
namespace xaml = Microsoft::UI::Xaml;
xaml::Markup::IXamlMetadataProvider metadata_provider();
bool verify_custom_resource();
namespace hosting = xaml::Hosting;
using Manager = hosting::WindowsXamlManager;
using Controller = Microsoft::UI::Dispatching::DispatcherQueueController;
using Color = winrt::Windows::UI::Color;

namespace
{
    using GetFactory = HRESULT(__stdcall*)(HSTRING, ::IActivationFactory**);
    GetFactory factory{};
    int32_t __stdcall activate(void* id, guid const& iid, void** result) noexcept
    {
        *result = nullptr;
        uint32_t count{};
        auto name = WindowsGetStringRawBuffer(static_cast<HSTRING>(id), &count);
        if (!std::wstring_view(name, count).starts_with(L"Microsoft.UI.Xaml."))
            return RoGetActivationFactory(static_cast<HSTRING>(id), iid, result);
        com_ptr<::IActivationFactory> value;
        auto hr = factory(static_cast<HSTRING>(id), value.put());
        return FAILED(hr) ? hr : value->QueryInterface(iid, result);
    }

    void check_condition(bool success, int line)
    {
        if (!success)
        {
            std::printf("failed at line %d\n", line);
            throw hresult_error(E_FAIL);
        }
    }
#define CHECK(...) check_condition(bool(__VA_ARGS__), __LINE__)

    template<class F>
    void until(F predicate, char const* operation)
    {
        auto deadline = GetTickCount64() + 15000;
        while (!predicate())
        {
            if (GetTickCount64() > deadline)
            {
                std::printf("timeout %s\n", operation);
                throw hresult_error(HRESULT_FROM_WIN32(ERROR_TIMEOUT));
            }
            MsgWaitForMultipleObjectsEx(0, nullptr, 10, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
            MSG msg{};
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
            {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
    }

    template<class T>
    auto complete(T const& operation)
    {
        until([&] { return operation.Status() != winrt::Windows::Foundation::AsyncStatus::Started; }, "render");
        return operation.GetResults();
    }

    void navigation(bool automation);
    void button_states(bool implicit);
    void deployment_charts();
    void deployment_tabular();

    struct App : xaml::ApplicationT<App, xaml::Markup::IXamlMetadataProvider>
    {
        static inline std::wstring_view scenario;
        static void verify_resources()
        {
            xaml::Controls::XamlControlsResources resources;
            auto height = [&] { return unbox_value<double>(resources.Lookup(box_value(L"ListViewItemMinHeight"))); };
            auto original = resources.Source().AbsoluteUri();
            CHECK(original == L"ms-appx:///Microsoft.UI.Xaml/Themes/themeresources.xaml");
            CHECK(!resources.UseCompactResources() && resources.ThemeDictionaries().Size() == 3);
            auto initial = resources.Size();
            auto sizeKey = box_value(L"ControlContentThemeFontSize");
            auto familyKey = box_value(L"ContentControlThemeFontFamily");
            CHECK(resources.HasKey(sizeKey) && resources.HasKey(familyKey));
            CHECK(unbox_value<double>(resources.Lookup(sizeKey)) == 14);
            auto font = resources.Lookup(familyKey).as<xaml::Media::FontFamily>();
            CHECK(!font.Source().empty() && font.Source() == xaml::Media::FontFamily::XamlAutoFontFamily().Source());
            auto style = resources.Lookup(box_value(L"DefaultButtonStyle")).as<xaml::Style>();
            CHECK(style.Setters().Size() == 15 && style.TargetType().Name == L"Microsoft.UI.Xaml.Controls.Button");
            int expressions{};
            for (auto const& value : style.Setters())
            {
                auto setter = value.as<xaml::Setter>();
                if (setter.Value().try_as<xaml::Data::BindingExpressionBase>()) ++expressions;
                if (setter.Property() == xaml::Controls::Control::FontWeightProperty())
                    CHECK(unbox_value<int32_t>(setter.Value()) == 400);
            }
            CHECK(expressions == 7);
            xaml::Controls::Button button;
            button.Style(style);
            CHECK(button.FontWeight().Weight == 400 && button.FontSize() == 14 && button.Padding().Left == 11);
            CHECK(height() == 40);
            hresult result{};
            try { resources.UseCompactResources(true); }
            catch (hresult_error const& error) { result = error.code(); }
            std::printf("switch %08X %d %u %ls\n", unsigned(result), resources.UseCompactResources(),
                resources.Size(), resources.Source().AbsoluteUri().c_str());
            CHECK(result == S_OK || result == E_INVALIDARG);
            if (result == S_OK)
            {
                CHECK(resources.UseCompactResources() && resources.ThemeDictionaries().Size() == 3);
                CHECK(resources.Source().AbsoluteUri() == L"ms-appx:///Microsoft.UI.Xaml/Themes/compact_themeresources.xaml");
                CHECK(height() == 32);
            }
            else CHECK(resources.Source().AbsoluteUri() == original && height() == 40);
            auto compact = resources.UseCompactResources();
            resources.UseCompactResources(false);
            CHECK(!resources.UseCompactResources() && resources.Source().AbsoluteUri() == original);
            CHECK(height() == 40 && resources.ThemeDictionaries().Size() == 3);
            std::printf("restored size %u\n", resources.Size());
            std::printf("result resources %u %08X %d %g %u %ls\n", initial, unsigned(result), compact,
                height(), style.Setters().Size(), font.Source().c_str());
        }

        static void verify_themes()
        {
            auto resources = xaml::ResourceDictionary();
            xaml::Application::LoadComponent(resources, winrt::Windows::Foundation::Uri(L"ms-appx:///themeresources.xaml"));
            auto padding = unbox_value<xaml::Thickness>(resources.Lookup(box_value(L"ButtonPadding")));
            auto themes = resources.ThemeDictionaries();
            auto dict = themes.Lookup(box_value(L"Default")).as<xaml::ResourceDictionary>();
            auto stroke = unbox_value<xaml::Thickness>(dict.Lookup(box_value(L"ButtonBorderThemeThickness")));
            auto radius = unbox_value<xaml::CornerRadius>(dict.Lookup(box_value(L"ControlCornerRadius")));
            auto brush = dict.Lookup(box_value(L"ButtonBackground")).as<xaml::Media::SolidColorBrush>();
            auto light = themes.Lookup(box_value(L"Light")).as<xaml::ResourceDictionary>();
            auto background = light.Lookup(box_value(L"ButtonBackground")).as<xaml::Media::SolidColorBrush>();
            CHECK(themes.Size() == 3 && themes.HasKey(box_value(L"HighContrast")));
            CHECK(padding.Left == 11 && padding.Top == 5 && padding.Right == 11 && padding.Bottom == 6);
            CHECK(stroke.Left == 1 && radius.TopLeft == 4);
            auto colorKey = box_value(L"ControlFillColorDefault");
            CHECK(unbox_value<Color>(dict.Lookup(colorKey)).A == 15);
            CHECK(unbox_value<Color>(light.Lookup(colorKey)).A == 179);
            // StaticResource resolves through the enclosing dictionary's active theme.
            CHECK(brush == background);
            CHECK(brush.Color() == unbox_value<Color>(resources.Lookup(colorKey)));
            CHECK(brush == dict.Lookup(box_value(L"ButtonBackground")).as<xaml::Media::SolidColorBrush>());
            auto elevation = [](auto const& values)
            {
                auto gradient = values.Lookup(box_value(L"ControlElevationBorderBrush")).template as<xaml::Media::LinearGradientBrush>();
                auto stops = gradient.GradientStops();
                CHECK(stops.Size() == 2 && gradient.MappingMode() == xaml::Media::BrushMappingMode::Absolute);
                CHECK(gradient.StartPoint().Y == 0 && gradient.EndPoint().Y == 3);
                CHECK(std::abs(stops.GetAt(0).Offset() - 0.33) < 0.00001 && stops.GetAt(1).Offset() == 1);
                return gradient;
            };
            auto darkBorder = elevation(dict);
            auto lightBorder = elevation(light);
            auto flip = lightBorder.RelativeTransform().as<xaml::Media::ScaleTransform>();
            CHECK(flip.ScaleX() == 1 && flip.ScaleY() == -1 && flip.CenterY() == 0.5);
            auto point = flip.TransformPoint({ 0, 1 });
            CHECK(point.Y == 0 && flip.Inverse().TransformPoint(point).Y == 1);
            std::printf("result themes %u %u %u %u %g %g %u %u %u %u\n", resources.Size(), themes.Size(),
                dict.Size(), light.Size(), radius.BottomRight, stroke.Bottom, brush.Color().A, background.Color().G,
                darkBorder.GradientStops().GetAt(0).Color().A, lightBorder.GradientStops().GetAt(1).Color().A);
        }
        xaml::Markup::IXamlMetadataProvider provider = metadata_provider();
        xaml::Markup::IXamlType GetXamlType(hstring const& name) { return provider.GetXamlType(name); }
        xaml::Markup::IXamlType GetXamlType(winrt::Windows::UI::Xaml::Interop::TypeName const& name)
        {
            return provider.GetXamlType(name);
        }
        com_array<xaml::Markup::XmlnsDefinition> GetXmlnsDefinitions() { return provider.GetXmlnsDefinitions(); }

        static inline std::string sequence;
        App()
        {
            CHECK(xaml::Application::Current() == get_strong().as<xaml::Application>());
            sequence += 'C';
        }
        ~App() { sequence += 'R'; }
        void OnLaunched(xaml::LaunchActivatedEventArgs const& args)
        {
            CHECK(args && args.Arguments().empty());
            auto app = xaml::Application::Current();
            CHECK(app.DispatcherShutdownMode() == xaml::DispatcherShutdownMode::OnLastWindowClose);
            CHECK(app.Resources() && app.Resources() == app.Resources());
            CHECK(app.DebugSettings() && app.DebugSettings() == app.DebugSettings());
            if (scenario == L"metadata") CHECK(verify_custom_resource());
            if (scenario == L"themes")
            {
                verify_themes();
                auto parent = xaml::Controls::Grid();
                auto child = xaml::Controls::Border();
                parent.Children().Append(child);
                auto initial = app.RequestedTheme() == xaml::ApplicationTheme::Light ? xaml::ElementTheme::Light : xaml::ElementTheme::Dark;
                auto alternate = initial == xaml::ElementTheme::Dark ? xaml::ElementTheme::Light : xaml::ElementTheme::Dark;
                CHECK(parent.ActualTheme() == initial && child.ActualTheme() == initial);
                child.ActualThemeChanged([](auto const&, auto const&)
                {
                    sequence += 'T';
                });
                parent.RequestedTheme(alternate);
                CHECK(child.ActualTheme() == alternate);
                parent.RequestedTheme(alternate);
                parent.ClearValue(xaml::FrameworkElement::RequestedThemeProperty());
                CHECK(child.ActualTheme() == initial);
                CHECK(sequence == "SC");
            }
            sequence += 'L';
            auto queue = Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();
            CHECK(queue.TryEnqueue([]
            {
                try
                {
                    if (scenario == L"resources") verify_resources();
                    if (scenario == L"charts") deployment_charts();
                    if (scenario == L"tabular") deployment_tabular();
                    if (scenario == L"navigation" || scenario == L"selection") navigation(scenario == L"selection");
                    if (scenario == L"states" || scenario == L"implicit") button_states(scenario == L"implicit");
                }
                catch (hresult_error const& error)
                {
                    std::fprintf(stderr, "Island %ls failed %08X %ls\n", scenario.data(),
                        unsigned(error.code()), error.message().c_str());
                    std::fflush(stdout);
                    throw;
                }
                sequence += 'Q';
                xaml::Application::Current().Exit();
            }));
        }
    };

    void application(std::wstring_view scenario)
    {
        App::scenario = scenario;
        CHECK(!xaml::Application::Current());
        xaml::Application::Start([](auto const& args)
        {
            CHECK(args && !xaml::Application::Current());
            App::sequence += 'S';
            make<App>();
            CHECK(xaml::Application::Current());
        });
        CHECK(!xaml::Application::Current());
        if (scenario == L"metadata" || scenario == L"resources" || scenario == L"charts" || scenario == L"tabular" ||
            scenario == L"navigation" || scenario == L"selection" || scenario == L"states" || scenario == L"implicit")
        {
            // The legacy process-wide metadata cache can still own the outer after
            // the queue has stopped. Preserve the release point in the trace.
            std::printf("metadata lifetime %s\n", App::sequence.c_str());
            CHECK(App::sequence == "SCLQR" || (!factory && App::sequence == "SCLQ"));
            if (scenario == L"metadata") std::puts("result metadata LegacyApp.Metric Label");
        }
        else if (scenario == L"themes")
        {
            std::printf("theme notifications %s\n", App::sequence.c_str());
            CHECK(App::sequence == "SCLQTTR");
        }
        else
        {
            CHECK(App::sequence == "SCLQR");
            std::printf("result app %s\n", App::sequence.c_str());
        }
    }

    struct Island
    {
        HWND hwnd{};
        hosting::DesktopWindowXamlSource source;
        xaml::Controls::Border panel;
        Color color{};
        int measured{}, unloaded{};
        winrt::event_token resized{}, detached{};

        Island(int slot, Color fill, bool visible) : color(fill)
        {
            hwnd = check_pointer(CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"XAML test",
                WS_POPUP, 20 + slot * 170, 30, 160, 100, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr));
            source.Initialize(Microsoft::UI::GetWindowIdFromWindow(hwnd));
            panel.Background(xaml::Media::SolidColorBrush(fill));
            panel.Width(50);
            panel.Height(40);
            panel.HorizontalAlignment(xaml::HorizontalAlignment::Left);
            panel.VerticalAlignment(xaml::VerticalAlignment::Top);
            resized = panel.SizeChanged([this](auto const&, auto const&) { ++measured; });
            detached = panel.Unloaded([this](auto const&, auto const&) { ++unloaded; });
            source.Content(panel);
            source.SiteBridge().MoveAndResize({ 0, 0, 160, 100 });
            source.SiteBridge().Show();
            if (visible) ShowWindow(hwnd, SW_SHOWNOACTIVATE);
            until([&] { return panel.XamlRoot() && panel.IsLoaded() && panel.ActualWidth() == 50; }, "initial layout");
            auto root = panel.XamlRoot();
            CHECK(root.ContentIsland() && root.ContentIsland().IsConnected());
            CHECK(root.ContentIslandEnvironment() == root.ContentIsland().Environment());
            CHECK(root.CoordinateConverter() && root.RasterizationScale() == root.ContentIsland().RasterizationScale());
        }

        void verify(int width)
        {
            panel.Width(width);
            until([&] { return panel.ActualWidth() == width; }, "resize");
            xaml::Media::Imaging::RenderTargetBitmap frame;
            complete(frame.RenderAsync(panel, 16, 16));
            auto pixels = complete(frame.GetPixelsAsync());
            CHECK(frame.PixelWidth() == 16 && frame.PixelHeight() == 16 && pixels.Length() == 1024);
            auto middle = pixels.data() + (8 * 16 + 8) * 4;
            CHECK(middle[0] == color.B && middle[1] == color.G && middle[2] == color.R && middle[3] == color.A);
        }

        void close()
        {
            if (!hwnd) return;
            source.Content(nullptr);
            until([&] { return !panel.IsLoaded() && unloaded == 1; }, "unload");
            panel.SizeChanged(resized);
            panel.Unloaded(detached);
            source.Close();
            source = nullptr;
            DestroyWindow(std::exchange(hwnd, nullptr));
        }

        ~Island() { if (hwnd) DestroyWindow(hwnd); }
    };

#include "DeploymentViews.inl"

    struct Thread
    {
        Controller controller = Controller::CreateOnCurrentThread();
        Manager manager = Manager::InitializeForCurrentThread();
        int shutdown{};
        bool reentered{};
        Thread()
        {
            auto app = xaml::Application::Current();
            CHECK(app && app.DispatcherShutdownMode() == xaml::DispatcherShutdownMode::OnExplicitShutdown);
            CHECK(Manager::GetForCurrentThread() == manager);
            manager.XamlShutdownCompletedOnThread([this](auto const& sender, auto const& args)
            {
                ++shutdown;
                auto deferral = args.GetDispatcherQueueDeferral();
                bool ended = sender == manager && !Manager::GetForCurrentThread();
                sender.Close();
                deferral.Complete();
                reentered = ended;
            });
        }

        void stop()
        {
            manager.Close();
            CHECK(!shutdown && Manager::GetForCurrentThread() == manager);
            controller.ShutdownQueue();
            CHECK(shutdown == 1 && reentered && !Manager::GetForCurrentThread());
            manager = nullptr;
            controller = nullptr;
        }
    };

    void automation()
    {
        Thread ui;
        {
            Island island(0, { 255, 0, 0, 0 }, true);
            namespace controls = xaml::Controls;
            using Properties = xaml::Automation::AutomationProperties;
            auto hwnd = Microsoft::UI::GetWindowFromWindowId(island.source.SiteBridge().WindowId());
            CHECK(hwnd);
            island.panel.Width(160);
            island.panel.Height(88);
            controls::Grid grid;
            controls::Button button;
            controls::Primitives::ToggleButton toggle;
            Properties::SetAutomationId(button, L"inspect");
            Properties::SetAutomationId(toggle, L"switch");
            Properties::SetName(button, L"Inspect");
            button.Width(160);
            button.Height(40);
            button.VerticalAlignment(xaml::VerticalAlignment::Top);
            toggle.Height(40);
            toggle.VerticalAlignment(xaml::VerticalAlignment::Bottom);
            std::string trace;
            auto threadId = GetCurrentThreadId();
            auto add = [&](char event) { CHECK(GetCurrentThreadId() == threadId); trace += event; };
            button.Click([&](auto const&, auto const&) { add('I'); });
            toggle.Click([&](auto const&, auto const&) { add('C'); });
            toggle.Checked([&](auto const&, auto const&) { add('T'); });
            grid.Children().Append(button);
            grid.Children().Append(toggle);
            island.panel.Child(grid);
            until([&] { return button.IsLoaded() && button.ActualWidth() == 160 && toggle.IsLoaded(); }, "controls");
            test::automation::inspect_process(hwnd);
            CHECK(trace == "ITC" && toggle.IsChecked().Value());
            island.close();
        }
        ui.stop();
        std::puts("result automation ITC");
    }

    void focus_first(Island const& island)
    {
        hosting::XamlSourceFocusNavigationRequest request(hosting::XamlSourceFocusNavigationReason::First);
        CHECK(island.source.NavigateFocus(request).WasFocusMoved());
        CHECK(island.source.HasFocus());
    }

    void post_key(Island const& island, UINT message, WPARAM key, LPARAM status)
    {
        // Only post to this test island's focused input site on this UI thread.
        auto target = GetFocus();
        CHECK(target && IsChild(island.hwnd, target));
        CHECK(GetWindowThreadProcessId(target, nullptr) == GetCurrentThreadId());
        check_bool(PostMessageW(target, message, key, status));
    }

    void transfer_focus()
    {
        Thread ui;
        std::string trace;
        {
            Island a(0, { 255, 0, 0, 0 }, true);
            Island b(1, { 255, 0, 0, 0 }, true);
            xaml::Controls::Button first, second;
            first.GotFocus([&](auto const&, auto const&) { trace += 'A'; });
            first.LostFocus([&](auto const&, auto const&) { trace += 'a'; });
            second.GotFocus([&](auto const&, auto const&) { trace += 'B'; });
            second.LostFocus([&](auto const&, auto const&) { trace += 'b'; });
            first.Click([&](auto const&, auto const&) { trace += 'X'; });
            second.Click([&](auto const&, auto const&) { trace += 'Y'; });
            a.panel.Child(first);
            b.panel.Child(second);
            until([&] { return first.IsLoaded() && second.IsLoaded(); }, "both islands");
            focus_first(a);
            until([&] { return trace.size() >= 2; }, "first focus");
            CHECK(trace == "AA");
            post_key(a, WM_KEYDOWN, VK_SPACE, 0x00390001);
            until([&] { return first.IsPressed(); }, "press in A");

            focus_first(b);
            until([&] { return trace.size() >= 5; }, "transfer to B");
            CHECK(trace == "AAaBB" && !a.source.HasFocus() && first.IsPressed());
            CHECK(first.FocusState() == xaml::FocusState::Keyboard && second.FocusState() == xaml::FocusState::Keyboard);
            post_key(b, WM_KEYUP, VK_SPACE, 0xc0390001);
            post_key(b, WM_KEYDOWN, VK_SPACE, 0x00390001);
            until([&] { return second.IsPressed(); }, "press in B");
            post_key(b, WM_KEYUP, VK_SPACE, 0xc0390001);
            until([&] { return trace.size() >= 6; }, "click in B");
            CHECK(trace == "AAaBBY" && first.IsPressed() && !second.IsPressed());

            focus_first(a);
            until([&] { return trace.size() >= 9; }, "return to A");
            CHECK(trace == "AAaBBYbAA" && !b.source.HasFocus());
            b.close();
            CHECK(second.FocusState() == xaml::FocusState::Unfocused && a.source.HasFocus());
            post_key(a, WM_KEYDOWN, VK_SPACE, 0x00390001);
            post_key(a, WM_KEYUP, VK_SPACE, 0xc0390001);
            until([&] { return trace.size() >= 10; }, "click in A");
            CHECK(trace == "AAaBBYbAAX" && !first.IsPressed());
            a.close();
            until([&] { return trace.size() >= 11; }, "unload A");
        }
        ui.stop();
        CHECK(trace == "AAaBBYbAAXa");
        std::printf("result focus %s\n", trace.c_str());
    }

    void button_states(bool implicit)
    {
        namespace c = xaml::Controls;
        using Vsm = xaml::VisualStateManager;
        c::XamlControlsResources resources;
        xaml::Application::Current().Resources().MergedDictionaries().Append(resources);
        std::string trace;
        weak_ref<c::ContentPresenter> released;
        {
            Island island(0, { 255, 0, 0, 0 }, true);
            island.panel.Width(120);
            c::Button button;
            namespace interop = winrt::Windows::UI::Xaml::Interop;
            auto name = get_class_name(button);
            auto type = box_value(interop::TypeName{ name, interop::TypeKind::Metadata });
            CHECK(resources.HasKey(type) && !resources.HasKey(box_value(name)));
            if (!implicit) button.Style(resources.Lookup(box_value(L"DefaultButtonStyle")).as<xaml::Style>());
            button.Measure({ 120, 40 });
            CHECK(button.DesiredSize().Width == (implicit ? 0 : 24) && button.DesiredSize().Height == (implicit ? 0 : 13));
            island.panel.Child(button);
            until([&] { return button.IsLoaded() && button.ActualWidth() > 0; }, "button layout");
            CHECK(button.ActualWidth() == 24 && button.ActualHeight() == 13);
            CHECK(button.Template() && !!button.Style() == !implicit);
            auto presenter = button.as<c::IControlProtected>().GetTemplateChild(L"ContentPresenter").as<c::ContentPresenter>();
            released = presenter;
            auto groups = Vsm::GetVisualStateGroups(presenter);
            CHECK(groups.Size() == 1);
            auto group = groups.GetAt(0);
            CHECK(group.Name() == L"CommonStates" && group.States().Size() == 4);
            CHECK(presenter.BackgroundTransition().Duration().count() == 830000);
            CHECK(group.CurrentState().Name() == L"Normal");
            xaml::Media::Imaging::RenderTargetBitmap bitmap;
            complete(bitmap.RenderAsync(button, 24, 13));
            auto pixels = complete(bitmap.GetPixelsAsync());
            CHECK(pixels.Length() == 24 * 13 * 4);
            auto sample = [&](int x, int y)
            {
                uint32_t value{};
                std::memcpy(&value, pixels.data() + (24 * y + x) * 4, sizeof(value));
                return value;
            };
            CHECK(!sample(0, 0) && !sample(23, 0) && !sample(0, 12) && !sample(23, 12));
            CHECK(sample(12, 0) && sample(12, 6) && sample(12, 12));
            auto changing = group.CurrentStateChanging([&](auto const&, auto const& args)
            {
                CHECK(args.Control() == button && args.NewState() == group.CurrentState());
                trace += char(args.OldState().Name()[0]);
                trace += '>';
            });
            auto changed = group.CurrentStateChanged([&](auto const&, auto const& args)
            {
                CHECK(args.Control() == button && args.NewState() == group.CurrentState());
                trace += char(args.NewState().Name()[0]);
            });
            auto verify = [&](hstring const& state, hstring const& resource, std::string_view expected)
            {
                until([&] { return trace.size() >= expected.size() && c::AnimatedIcon::GetState(presenter) == state; }, "state");
                CHECK(trace == expected && group.CurrentState().Name() == state);
                CHECK(presenter.Background() == resources.Lookup(box_value(resource)));
            };
            CHECK(Vsm::GoToState(button, L"PointerOver", false));
            CHECK(trace.empty() && group.CurrentState().Name() == L"PointerOver");
            CHECK(c::AnimatedIcon::GetState(presenter) == L"Normal");
            verify(L"PointerOver", L"ButtonBackgroundPointerOver", "N>P");
            CHECK(Vsm::GoToState(button, L"PointerOver", false));
            CHECK(Vsm::GoToState(button, L"Pressed", false));
            verify(L"Pressed", L"ButtonBackgroundPressed", "N>PP>P");
            CHECK(Vsm::GoToState(button, L"Normal", false));
            verify(L"Normal", L"ButtonBackground", "N>PP>PP>N");
            CHECK(!Vsm::GoToState(button, L"Unknown", false));
            button.IsEnabled(false);
            CHECK(group.CurrentState().Name() == L"Normal");
            until([&] { return trace.size() >= 12; }, "disabled");
            CHECK(group.CurrentState().Name() == L"Disabled");
            CHECK(presenter.Background() == resources.Lookup(box_value(L"ButtonBackgroundDisabled")));
            button.IsEnabled(true);
            verify(L"Normal", L"ButtonBackground", "N>PP>PP>NN>DD>N");
            std::printf("raster %08X %08X %08X %08X %08X\n", sample(12, 0), sample(12, 6), sample(12, 12),
                sample(0, 6), sample(23, 6));
            std::printf("bitmap ");
            for (uint32_t i = 0; i < pixels.Length(); ++i) std::printf("%02X", pixels.data()[i]);
            std::puts("");
            auto settled = trace;
            if (factory && !implicit)
            {
                // Remove the subtree before another layout pass can consume
                // the pending state change. Keep the control alive across Close.
                button.IsEnabled(false);
                CHECK(group.CurrentState().Name() == L"Normal");
            }
            island.panel.Child(nullptr);
            island.close();
            if (factory && !implicit)
            {
                bool drained{};
                namespace dispatch = Microsoft::UI::Dispatching;
                auto queue = dispatch::DispatcherQueue::GetForCurrentThread();
                CHECK(queue.TryEnqueue(dispatch::DispatcherQueuePriority::Low, [&] { drained = true; }));
                until([&] { return drained; }, "pending state at shutdown");
                CHECK(trace == settled && group.CurrentState().Name() == L"Normal");
                std::puts("pending state canceled");
            }
            group.CurrentStateChanging(changing);
            group.CurrentStateChanged(changed);
        }
        until([&] { return !released.get(); }, "presenter release");
        std::printf("result %s 24 13 %s released\n", implicit ? "implicit" : "states", trace.c_str());
    }

    xaml::Style verify_navigation_styles()
    {
        namespace interop = winrt::Windows::UI::Xaml::Interop;
        namespace c = xaml::Controls;
        xaml::ResourceDictionary dictionary;
        dictionary.Source(winrt::Windows::Foundation::Uri(L"ms-appx:///Microsoft.UI.Xaml/Themes/generic.xaml"));
        CHECK(dictionary.Size() == 90);
        auto lookup = [&](hstring const& name, uint32_t count, int expectedExpressions)
        {
            auto type = box_value(interop::TypeName{ name, interop::TypeKind::Metadata });
            auto style = dictionary.Lookup(type).as<xaml::Style>();
            CHECK(style.TargetType().Name == name && style.Setters().Size() == count);
            int expressions{}, templates{};
            for (auto const& entry : style.Setters())
            {
                auto setter = entry.as<xaml::Setter>();
                if (setter.Value().try_as<xaml::Data::BindingExpressionBase>()) ++expressions;
                if (setter.Property() == c::Control::TemplateProperty())
                {
                    auto controlTemplate = setter.Value().as<c::ControlTemplate>();
                    CHECK(controlTemplate.TargetType().Name == name);
                    ++templates;
                }
            }
            CHECK(expressions == expectedExpressions && templates == 1);
            return style;
        };
        auto nav = lookup(L"Microsoft.UI.Xaml.Controls.NavigationView", 5, 2);
        auto item = lookup(L"Microsoft.UI.Xaml.Controls.NavigationViewItem", 13, 7);
        auto toggle = nav.Setters().GetAt(0).as<xaml::Setter>();
        CHECK(toggle.Property() == c::NavigationView::PaneToggleButtonStyleProperty());
        CHECK(toggle.Value().as<xaml::Style>().TargetType().Name == L"Microsoft.UI.Xaml.Controls.Button");
        CHECK(nav.Setters().GetAt(2).as<xaml::Setter>().Property() == c::NavigationView::CompactPaneLengthProperty());
        CHECK(item.Setters().GetAt(3).as<xaml::Setter>().Property() == c::Control::BorderThicknessProperty());

        c::ScrollViewer viewer;
        auto mode = c::ScrollViewer::HorizontalScrollModeProperty();
        viewer.HorizontalScrollMode(c::ScrollMode::Enabled);
        CHECK(c::ScrollViewer::GetHorizontalScrollMode(viewer) == c::ScrollMode::Enabled);
        c::ScrollViewer::SetHorizontalScrollMode(viewer, c::ScrollMode::Disabled);
        CHECK(viewer.HorizontalScrollMode() == c::ScrollMode::Disabled);
        CHECK(unbox_value<c::ScrollMode>(viewer.GetValue(mode)) == c::ScrollMode::Disabled);

        c::NavigationViewItem entry;
        entry.Style(item);
        CHECK(entry.ApplyTemplate() && !entry.ApplyTemplate());
        auto parts = entry.as<c::IControlProtected>();
        auto root = parts.GetTemplateChild(L"NVIRootGrid").as<c::Grid>();
        CHECK(root.Children().Size() == 1 && root.RowDefinitions().Size() == 2);
        auto presenter = parts.GetTemplateChild(L"NavigationViewItemPresenter").as<c::Primitives::NavigationViewItemPresenter>();
        CHECK(presenter == root.Children().GetAt(0) && presenter.Style());
        auto states = xaml::VisualStateManager::GetVisualStateGroups(root);
        CHECK(states.Size() == 1 && states.GetAt(0).States().Size() == 3);
        CHECK(states.GetAt(0).CurrentState().Name() == L"OnLeftNavigation");
        auto attached = c::Primitives::FlyoutBase::GetAttachedFlyout(root).as<c::Flyout>();
        CHECK(attached == parts.GetTemplateChild(L"ChildrenFlyout"));
        CHECK(attached.Placement() == c::Primitives::FlyoutPlacementMode::RightEdgeAlignedTop);
        CHECK(attached.FlyoutPresenterStyle().Setters().Size() == 9);
        auto host = parts.GetTemplateChild(L"NavigationViewItemMenuItemsHost").as<c::ItemsRepeater>();
        CHECK(host == parts.GetTemplateChild(L"NavigationViewItemMenuItemsHost") && root.Children().Size() == 2);
        CHECK(host.Visibility() == xaml::Visibility::Collapsed && c::Grid::GetRow(host) == 1);
        CHECK(host.Layout().as<c::StackLayout>().Orientation() == c::Orientation::Vertical);
        return nav;
    }

    void navigation(bool automation)
    {
        namespace c = xaml::Controls;
        std::string trace, modes;
        weak_ref<c::NavigationView> owner;
        weak_ref<c::NavigationViewItem> selected;
        xaml::Application::Current().Resources().MergedDictionaries().Append(c::XamlControlsResources());
        auto style = verify_navigation_styles();
        weak_ref<c::Grid> templateRoot;
        {
            Island island(0, { 255, 0, 0, 0 }, true);
            island.source.SiteBridge().MoveAndResize({ 0, 0, 680, 400 });
            island.panel.Width(640);
            island.panel.Height(380);
            c::NavigationView nav;
            c::NavigationViewItem first, second;
            owner = nav;
            selected = second;
            auto mode = nav.DisplayModeChanged([&](auto const&, auto const& args)
            {
                CHECK(nav.DisplayMode() == args.DisplayMode());
                modes += char('0' + int(args.DisplayMode()));
            });
            nav.Style(style);
            nav.IsSettingsVisible(false);
            nav.IsPaneOpen(true);
            nav.PaneDisplayMode(c::NavigationViewPaneDisplayMode::Left);
            first.Content(box_value(L"First"));
            second.Content(box_value(L"Second"));
            using Properties = xaml::Automation::AutomationProperties;
            Properties::SetAutomationId(nav, L"navigation");
            Properties::SetAutomationId(first, L"first");
            Properties::SetAutomationId(second, L"second");
            nav.MenuItems().Append(first);
            nav.MenuItems().Append(second);
            auto selection = nav.SelectionChanged([&](auto const&, auto const& args)
            {
                CHECK(nav.SelectedItem() == args.SelectedItem() && args.SelectedItem() == args.SelectedItemContainer());
                trace += args.SelectedItem() == first ? 'A' : args.SelectedItem() == second ? 'B' : !args.SelectedItem() ? '-' : '?';
            });
            auto invoked = nav.ItemInvoked([&](auto const&, auto const& args)
            {
                auto item = args.InvokedItemContainer().template as<c::NavigationViewItem>();
                CHECK(unbox_value<hstring>(args.InvokedItem()) == unbox_value<hstring>(item.Content()));
                trace += item == first ? 'I' : item == second ? 'J' : '?';
            });
            auto fg = first.GotFocus([&](auto const&, auto const&) { trace += 'F'; });
            auto sg = second.GotFocus([&](auto const&, auto const&) { trace += 'G'; });
            auto expect = [&](std::string_view expected)
            {
                until([&] { return trace.size() >= expected.size(); }, "navigation events");
                CHECK(trace == expected);
            };
            auto press = [&](WPARAM key, LPARAM code)
            {
                post_key(island, WM_KEYDOWN, key, code);
                post_key(island, WM_KEYUP, key, code | 0xc0000000);
            };
            island.panel.Child(nav);
            until([&] { return first.IsLoaded() && second.IsLoaded() && first.ActualWidth() == 320; }, "items");
            CHECK(first.ActualHeight() == 40 && modes == "2" && nav.IsPaneOpen());
            {
                auto parts = nav.as<c::IControlProtected>();
                auto root = parts.GetTemplateChild(L"RootGrid").as<c::Grid>();
                templateRoot = root;
                CHECK(root.IsLoaded() && root.Children().Size() == 2);
                CHECK(xaml::VisualStateManager::GetVisualStateGroups(root).Size() == 12);
                auto split = parts.GetTemplateChild(L"RootSplitView").as<c::SplitView>();
                CHECK(split.IsPaneOpen() && split.CompactPaneLength() == nav.CompactPaneLength());
            }
            if (automation)
            {
                auto hwnd = Microsoft::UI::GetWindowFromWindowId(island.source.SiteBridge().WindowId());
                CHECK(hwnd);
                test::automation::inspect_process(hwnd, true);
                std::printf("selection trace %s\n", trace.c_str());
                CHECK(!nav.SelectedItem() && !first.IsSelected() && !second.IsSelected());
                expect("IAIJB-");
            }
            else
            {
                CHECK(first.Focus(xaml::FocusState::Keyboard));
                expect("FF");
                press(VK_RETURN, 0x001c0001);
                expect("FFIA");
                press(VK_RETURN, 0x001c0001);
                expect("FFIAI");
                press(VK_DOWN, 0x01500001);
                expect("FFIAIG");
                CHECK(first.IsSelected() && !second.IsSelected() && second.FocusState() == xaml::FocusState::Keyboard);
                press(VK_SPACE, 0x00390001);
                expect("FFIAIGJB");
                CHECK(!first.IsSelected() && second.IsSelected() && nav.IsPaneOpen());
            }

            // Keep dispatching until the legacy selection indicator's 600 ms
            // composition batch has delivered its completion callback.
            if (!factory)
            {
                auto deadline = GetTickCount64() + 1000;
                until([&] { return GetTickCount64() >= deadline; }, "selection indicator");
            }
            if (!automation)
            {
                using Pane = c::NavigationViewPaneDisplayMode;
                nav.PaneDisplayMode(Pane::LeftCompact);
                until([&] { return first.ActualWidth() == 48 && !nav.IsPaneOpen(); }, "compact");
                CHECK(second.FocusState() == xaml::FocusState::Unfocused);
                nav.PaneDisplayMode(Pane::LeftMinimal);
                until([&] { return modes.size() >= 3; }, "minimal");
                nav.PaneDisplayMode(Pane::Auto);
                until([&] { return modes.size() >= 4; }, "auto");
                for (auto width : { 641., 1008., 640., 641. })
                {
                    auto count = modes.size();
                    island.panel.Width(width);
                    until([&] { return nav.ActualWidth() == width && modes.size() > count; }, "adaptive mode");
                    CHECK(nav.IsPaneOpen() == (width == 1008));
                }
                CHECK(modes == "21001201" && trace == "FFIAIGJB");
            }
            first.GotFocus(fg);
            second.GotFocus(sg);
            nav.DisplayModeChanged(mode);
            nav.SelectionChanged(selection);
            nav.ItemInvoked(invoked);
            island.panel.Child(nullptr);
            until([&] { return !nav.IsLoaded() && !second.IsLoaded(); }, "navigation detach");
            CHECK(!nav.ActualWidth() && !second.ActualHeight());
            if (automation) CHECK(!nav.SelectedItem() && !second.IsSelected());
            else CHECK(nav.SelectedItem() == second && second.IsSelected());
            island.close();
        }
        until([&] { return !owner.get() && !selected.get() && !templateRoot.get(); }, "navigation release");
        std::printf("result %s %s %s released\n", automation ? "selection" : "navigation", trace.c_str(), modes.c_str());
    }

    void reconnect()
    {
        Thread ui;
        std::string trace;
        {
            Island island(0, { 255, 0, 0, 0 }, true);
            xaml::Controls::Grid grid;
            xaml::Controls::Border child;
            child.Width(28);
            child.Height(26);
            grid.Children().Append(child);
            auto width = xaml::FrameworkElement::ActualWidthProperty();
            auto token = child.RegisterPropertyChangedCallback(width, [&](auto const&, auto const&) { trace += 'W'; });
            auto size = child.SizeChanged([&](auto const&, auto const& args)
            {
                CHECK(args.PreviousSize().Width == 0 && args.NewSize().Width == 28);
                trace += 'S';
            });
            auto load = child.Loaded([&](auto const&, auto const&)
            {
                CHECK(child.IsLoaded() && grid.ActualWidth() == 50 && child.ActualWidth() == 28);
                CHECK(child.RenderSize().Height == 26 && child.DesiredSize().Width == 28);
                trace += 'L';
            });
            auto unload = child.Unloaded([&](auto const&, auto const&)
            {
                CHECK(!child.RenderSize().Width && !grid.ActualWidth());
                CHECK(!child.IsLoaded() && child.ActualWidth() == (grid.IsLoaded() ? 0 : 28));
                trace += 'U';
            });
            CHECK(!child.ActualWidth());
            island.panel.Child(grid);
            CHECK(grid.IsLoaded() && !child.IsLoaded() && !child.ActualWidth() && trace.empty());
            until([&] { return trace.size() >= 2; }, "first layout");
            CHECK(trace == "SL");
            island.panel.Child(nullptr);
            CHECK(!child.IsLoaded() && !child.RenderSize().Width && !child.DesiredSize().Width);
            CHECK(!grid.ActualWidth() && child.ActualWidth() == 28 && child.ActualSize().y == 26);
            CHECK(unbox_value<double>(child.GetValue(width)) == 28);
            island.panel.Child(grid);
            CHECK(grid.IsLoaded() && !child.IsLoaded() && !child.ActualWidth() && trace == "SL");
            until([&] { return trace.size() >= 5; }, "second layout");
            CHECK(trace == "SLUSL");
            island.panel.Child(nullptr);
            until([&] { return trace.size() >= 6; }, "second unload");
            CHECK(trace == "SLUSLU");
            child.UnregisterPropertyChangedCallback(width, token);
            child.SizeChanged(size);
            child.Loaded(load);
            child.Unloaded(unload);
            island.close();
        }
        ui.stop();
        std::printf("result reconnect %s\n", trace.c_str());
    }

    void keyboard()
    {
        Thread ui;
        std::string trace;
        {
            Island island(0, { 255, 0, 0, 0 }, true);
            xaml::Controls::Button button;
            auto source = island.source;
            button.GotFocus([&](auto const&, auto const&) { trace += 'G'; });
            button.LostFocus([&](auto const&, auto const&) { trace += 'L'; });
            button.PreviewKeyDown([&](auto const&, auto const& args)
            {
                CHECK(!args.KeyStatus().IsKeyReleased && args.KeyStatus().RepeatCount == 1);
                trace += 'D';
            });
            button.PreviewKeyUp([&](auto const&, auto const& args)
            {
                CHECK(args.KeyStatus().IsKeyReleased && args.KeyStatus().WasKeyDown);
                trace += 'U';
            });
            button.KeyDown([&](auto const&, auto const&) { trace += 'd'; });
            button.KeyUp([&](auto const&, auto const&) { trace += 'u'; });
            button.Click([&](auto const&, auto const&) { trace += 'C'; });
            island.panel.PreviewKeyDown([&](auto const&, auto const&) { trace += 'P'; });
            island.panel.PreviewKeyUp([&](auto const&, auto const&) { trace += 'Q'; });
            auto pressed = xaml::Controls::Primitives::ButtonBase::IsPressedProperty();
            auto token = button.RegisterPropertyChangedCallback(pressed,
                [&](auto const&, auto const&) { trace += button.IsPressed() ? '+' : '-'; });
            source.GotFocus([&](auto const&, auto const&) { trace += 'F'; });
            auto expect = [&](std::string const& expected)
            {
                until([&] { return trace.size() >= expected.size(); }, "keyboard route");
                if (trace != expected) std::printf("expected %s, received %s\n", expected.c_str(), trace.c_str());
                CHECK(trace == expected);
            };

            island.panel.Child(button);
            until([&] { return button.IsLoaded() && button.ActualWidth() > 0; }, "button layout");
            focus_first(island);
            CHECK(button.FocusState() == xaml::FocusState::Keyboard && trace.empty());
            expect("GG");
            post_key(island, WM_KEYDOWN, VK_SPACE, 0x00390001);
            expect("GGPD+");
            post_key(island, WM_KEYUP, VK_SPACE, 0xc0390001);
            expect("GGPD+QUC-");
            post_key(island, WM_KEYDOWN, VK_RETURN, 0x001c0001);
            expect("GGPD+QUC-PD+");
            post_key(island, WM_KEYUP, VK_RETURN, 0xc01c0001);
            expect("GGPD+QUC-PD+QUC-");

            island.panel.Child(nullptr);
            expect("GGPD+QUC-PD+QUC-L");
            CHECK(button.FocusState() == xaml::FocusState::Unfocused && source.HasFocus());
            island.panel.Child(button);
            until([&] { return button.IsLoaded(); }, "reattach");
            focus_first(island);
            expect("GGPD+QUC-PD+QUC-LG");
            button.UnregisterPropertyChangedCallback(pressed, token);
            island.panel.Child(nullptr);
            expect("GGPD+QUC-PD+QUC-LGL");
            island.close();
        }
        ui.stop();
        std::printf("result keyboard %s\n", trace.c_str());
    }

    void pixels()
    {
        Thread ui;
        {
            Island island(0, { 255, 0, 0, 0 }, true);
            island.panel.Width(64);
            island.panel.Height(32);
            test::WindowPixels output(island.hwnd);
            auto scale = island.panel.XamlRoot().RasterizationScale();
            xaml::ResourceDictionary scene;
            xaml::Application::LoadComponent(scene, winrt::Windows::Foundation::Uri(L"ms-appx:///Scene.xaml"));
            using Border = xaml::Controls::Border;
            using Brush = xaml::Media::SolidColorBrush;
            auto parsed = scene.Lookup(box_value(L"Tile")).as<Border>();
            try { island.panel.Child(parsed); CHECK(false); }
            catch (hresult_invalid_argument const&) {}
            CHECK(!island.panel.Child() && scene.Lookup(box_value(L"Tile")) == parsed);
            scene.Remove(box_value(L"Tile"));

            auto reject = [](auto&& operation)
            {
                try { operation(); }
                catch (hresult_error const& e) { CHECK(e.code() == HRESULT(0x800F1000)); return; }
                CHECK(false);
            };
            xaml::ResourceDictionary other;
            auto key = box_value(L"Other");
            Border item;
            other.Insert(key, item);
            reject([&] { other.Insert(box_value(L"Next"), item); });
            reject([&] { scene.Insert(key, item); });
            CHECK(other.Size() == 1 && !scene.HasKey(key));
            other.Clear();
            island.panel.Child(item);
            reject([&] { other.Insert(key, item); });
            island.panel.Child(nullptr);
            Border direct, bound;
            Color fill{ 255, 35, 69, 103 }, stroke{ 255, 152, 118, 84 };
            direct.Width(64);
            direct.Height(32);
            direct.Background(Brush(fill));
            direct.BorderBrush(Brush(stroke));
            direct.BorderThickness({ 8, 8, 8, 8 });
            auto bind = [&](xaml::DependencyProperty const& dp, hstring const& path)
            {
                xaml::Data::Binding expression;
                expression.Source(direct);
                expression.Path(xaml::PropertyPath(path));
                bound.SetBinding(dp, expression);
            };
            bind(xaml::FrameworkElement::WidthProperty(), L"Width");
            bind(xaml::FrameworkElement::HeightProperty(), L"Height");
            bind(Border::BorderThicknessProperty(), L"BorderThickness");
            bind(Border::BorderBrushProperty(), L"BorderBrush");
            bind(Border::BackgroundProperty(), L"Background");
            auto frame_check = [&](xaml::FrameworkElement const& tile, Color background)
            {
                island.panel.Child(tile);
                until([&] { return tile.IsLoaded() && tile.ActualWidth() == 64 && tile.ActualHeight() == 32; }, "tile");
                if (auto grid = tile.try_as<xaml::Controls::Grid>())
                {
                    CHECK(grid.RowDefinitions().Size() == 3 && grid.ColumnDefinitions().Size() == 3);
                    CHECK(grid.RowDefinitions().GetAt(2).Height().GridUnitType == xaml::GridUnitType::Auto);
                    CHECK((grid.ColumnDefinitions().GetAt(1).Width() == xaml::GridLength{ 2, xaml::GridUnitType::Star }));
                    CHECK(grid.RowDefinitions().GetAt(1).ActualHeight() == 16);
                    CHECK(grid.ColumnDefinitions().GetAt(1).ActualWidth() == 48);
                    auto center = grid.Children().GetAt(1).as<Border>();
                    CHECK(center.ActualWidth() == 48 && center.ActualHeight() == 16);
                    CHECK(xaml::Controls::Grid::GetRow(center) == 1 && xaml::Controls::Grid::GetColumn(center) == 1);
                }
                xaml::Media::Imaging::RenderTargetBitmap frame;
                complete(frame.RenderAsync(tile, 64, 32));
                auto bytes = complete(frame.GetPixelsAsync());
                CHECK(frame.PixelWidth() == 64 && frame.PixelHeight() == 32 && bytes.Length() == 64 * 32 * 4);
                for (unsigned y = 0; y < 32; ++y)
                    for (unsigned x = 0; x < 64; ++x)
                    {
                        auto pixel = bytes.data() + 4 * (y * 64 + x);
                        auto color = x < 8 || y < 8 || x >= 56 || y >= 24 ? stroke : background;
                        if (pixel[0] != color.B || pixel[1] != color.G || pixel[2] != color.R || pixel[3] != 255)
                        {
                            std::printf("unexpected pixel (%u,%u) BGRA %u %u %u %u\n",
                                x, y, pixel[0], pixel[1], pixel[2], pixel[3]);
                            throw hresult_error(E_FAIL);
                        }
                    }
                until([&] { return output.matches(scale, background, stroke); }, "composed tile");
                island.panel.Child(nullptr);
                until([&] { return !tile.IsLoaded(); }, "tile unload");
                until([&] { return output.matches(scale, island.color, island.color); }, "composed background");
            };
            auto verify = [&](Border const& tile, Color background)
            {
                CHECK(tile.Width() == 64 && tile.Height() == 32);
                CHECK(tile.GetValue(Border::BackgroundProperty()) == tile.Background());
                CHECK(tile.Background().as<Brush>().Color() == background);
                CHECK(tile.BorderBrush().as<Brush>().Color() == stroke);
                CHECK((tile.BorderThickness() == xaml::Thickness{ 8, 8, 8, 8 }));
                frame_check(tile, background);
            };
            auto cells = scene.Lookup(box_value(L"Cells")).as<xaml::Controls::Grid>();
            scene.Remove(box_value(L"Cells"));
            frame_check(cells, fill);
            auto markup = scene.Lookup(box_value(L"Bound")).as<Border>();
            scene.Remove(box_value(L"Bound"));
            markup.DataContext(direct);
            auto width = markup.GetBindingExpression(xaml::FrameworkElement::WidthProperty());
            CHECK(width && width.ParentBinding().Path().Path() == L"Width");
            for (auto const& tile : { parsed, direct, bound, markup }) verify(tile, fill);
            Color changed{ 255, 201, 19, 31 };
            direct.Background(Brush(changed));
            verify(bound, changed);
            verify(markup, changed);
            markup.DataContext(parsed);
            verify(markup, fill);
            verify(parsed, fill);
            weak_ref<Border> part;
            weak_ref<xaml::Controls::Button> owner;
            {
                xaml::Controls::Button button;
                owner = button;
                button.Background(Brush(fill));
                button.Template(scene.Lookup(box_value(L"Relative")).as<xaml::Controls::ControlTemplate>());
                island.panel.Child(button);
                until([&] { return button.IsLoaded() && button.ActualWidth() > 0; }, "relative binding");
                auto body = button.as<xaml::Controls::IControlProtected>().GetTemplateChild(L"Body").as<Border>();
                part = body;
                auto self = body.GetBindingExpression(xaml::FrameworkElement::HeightProperty());
                auto parent = body.GetBindingExpression(Border::BackgroundProperty());
                CHECK(self && self.ParentBinding().RelativeSource().Mode() == xaml::Data::RelativeSourceMode::Self);
                CHECK(parent && parent.ParentBinding().RelativeSource().Mode() == xaml::Data::RelativeSourceMode::TemplatedParent);
                CHECK(body.Height() == 16 && body.Background() == button.Background());
                button.Background(Brush(changed));
                body.Width(24);
                until([&] { return body.Height() == 24 && body.Background() == button.Background(); }, "binding refresh");
                island.panel.Child(nullptr);
            }
            until([&] { return !owner.get() && !part.get(); }, "relative binding release");
            island.close();
        }
        ui.stop();
        std::puts("result pixels 64 32 9 composed 18 relative released");
    }

    void concurrent(bool simultaneous)
    {
        std::atomic<int> phase{};
        std::exception_ptr failure;
        std::thread second([&]
        {
            try
            {
                init_apartment(apartment_type::single_threaded);
                Thread ui;
                {
                    Island d(2, { 255, 245, 128, 7 }, true);
                    d.verify(60);
                    phase = 1;
                    until([&] { return phase >= 2; }, "first thread");
                    if (phase == 4) throw hresult_error(E_ABORT);
                    d.verify(100);
                    d.close();
                }
                phase = 3;
                if (simultaneous) until([&] { return phase == 4; }, "simultaneous shutdown");
                ui.stop();
                uninit_apartment();
            }
            catch (...) { failure = std::current_exception(); phase = 5; }
        });
        try
        {
            Thread ui;
            {
                Island c(0, { 255, 12, 45, 200 }, true);
                until([&] { return phase >= 1; }, "second thread");
                if (phase == 5) throw hresult_error(E_FAIL);
                c.verify(80);
                c.close();
            }
            if (!simultaneous) ui.stop();
            phase = 2;
            until([&] { return phase >= 3; }, "remaining root");
            if (simultaneous)
            {
                phase = 4;
                ui.stop();
            }
        }
        catch (...)
        {
            phase = 4;
            second.join();
            if (failure) std::rethrow_exception(failure);
            throw;
        }
        second.join();
        if (failure) std::rethrow_exception(failure);
        std::printf("result %s 60 80 100 shutdown 1 1\n", simultaneous ? "concurrent" : "sequential");
    }

    void roots(bool visible)
    {
        Thread ui;
        {
            Island a(0, { 255, 191, 33, 56 }, visible);
            Island b(1, { 255, 10, 152, 40 }, visible);
            CHECK(a.panel.XamlRoot() != b.panel.XamlRoot());
            b.verify(50);
            auto before = b.measured;
            a.verify(70);
            CHECK(b.panel.ActualWidth() == 50 && before > 0 && b.measured == before);
            b.verify(60);
            a.close();
            b.verify(90);
            b.close();
            CHECK(!ui.shutdown);
        }
        {
            Island c(0, { 255, 11, 45, 202 }, visible);
            c.verify(64);
            c.close();
        }
        ui.stop();
        std::printf("result %s 70 50 60 90 64 shutdown %d\n", visible ? "visible" : "hidden", ui.shutdown);
    }
}

int wmain(int argc, wchar_t** argv) try
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc == 3 && std::wstring_view(argv[1]) == L"--navigation-client")
    {
        test::automation::inspect_navigation(reinterpret_cast<HWND>(std::stoull(argv[2])));
        return 0;
    }
    if (argc == 3 && std::wstring_view(argv[1]) == L"--automation-client")
    {
        test::automation::inspect_window(reinterpret_cast<HWND>(std::stoull(argv[2])));
        return 0;
    }
    bool component = argc > 4 && std::wstring_view(argv[1]) == L"--component";
    bool deployed = component || (argc == 3 && std::wstring_view(argv[2]) == L"--deployment");
    test::DeploymentContext deployment(deployed);
    init_apartment(apartment_type::single_threaded);
    if (component)
    {
        test::component_factories(deployment, argv[3], argc - 4, argv + 4);
        if (std::wstring_view(argv[3]) != L"absent")
            test::component_themes(std::wstring_view(argv[2]) == L"charts" ?
                L"Microsoft.UI.Xaml.Controls.Charts" : L"Microsoft.UI.Xaml.Controls.Tabular");
        deployment.verify();
        clear_factory_cache();
        uninit_apartment();
        return 0;
    }
    if (argc == 3 && !deployed)
    {
        auto module = check_pointer(LoadLibraryW(argv[2]));
        factory = reinterpret_cast<GetFactory>(check_pointer(GetProcAddress(module, "DllGetActivationFactory")));
        winrt_activation_handler = activate;
    }
    auto scenario = std::wstring_view(argv[1]);
    if (scenario == L"app" || scenario == L"metadata" || scenario == L"themes" || scenario == L"resources" ||
        scenario == L"navigation" || scenario == L"selection" || scenario == L"states" || scenario == L"implicit" ||
        (deployed && (scenario == L"charts" || scenario == L"tabular"))) application(scenario);
    else if (scenario == L"pixels") pixels();
    else if (scenario == L"reconnect") reconnect();
    else if (scenario == L"keyboard") keyboard();
    else if (scenario == L"focus") transfer_focus();
    else if (scenario == L"automation") automation();
    else if (scenario == L"sequential" || scenario == L"concurrent") concurrent(scenario == L"concurrent");
    else roots(scenario == L"visible");
    CHECK(!!GetModuleHandleW(L"Microsoft.UI.Xaml.dll") == !factory);
    deployment.verify();
    clear_factory_cache();
    winrt_activation_handler = nullptr;
    uninit_apartment();
    return 0;
}
catch (hresult_error const& error)
{
    std::printf("error %08X %ls\n", unsigned(error.code()), error.message().c_str());
    return 1;
}
