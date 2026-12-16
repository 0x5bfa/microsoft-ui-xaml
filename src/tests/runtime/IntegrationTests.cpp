// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "WinUI.enumTypes.g.h"
#include <winrt/Microsoft.UI.Private.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Documents.h>
#include <winrt/Microsoft.UI.Xaml.Markup.h>
#include <winrt/Microsoft.Windows.ApplicationModel.Resources.h>
#include <winrt/Windows.Data.Xml.Dom.h>
#include "runtime/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ControlTemplate/ControlTemplate.h"
#include "runtime/Microsoft.UI.Xaml.Controls/NavigationView/NavigationView.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Border/Border.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RelativePanel/RelativePanel.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/AcceleratorRouting.h"
#include "runtime/Microsoft.UI.Xaml.Input/AccessKeyManager/AccessKeyManager.h"
#include "runtime/Microsoft.UI.Xaml/VisualState/VisualState.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateManager/VisualStateManager.h"
#include "WinUI.trace.g.h"

#include <cstdio>
#include <cwchar>
#include <fstream>
#include <iterator>
#include <limits>
#include <thread>
#include <barrier>
#include <shcore.h>
#include "../AutomationClient.h"

static_assert(static_cast<uint16_t>(mux::runtime::StableEventIndex::UIElement_KeyDown) == 23);
static_assert(static_cast<uint16_t>(mux::runtime::StableEtwMethodIndex::VisualStateManager_GoToState) == 131);

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RelativePanelLayoutTestAccess
    {
        using Slot = RelativePanel::LayoutSlot;
        static auto layout(Controls::RelativePanel const& panel, mux::runtime::Size size, bool measure,
            std::span<Slot> slots = {})
        {
            return get_self<RelativePanel>(panel)->layout(size, measure, slots);
        }
    };
}

namespace
{
    using namespace winrt;
    using namespace mux::runtime;
    namespace ui = winrt::Microsoft::UI::Xaml;
    namespace controls = ui::Controls;
    namespace peers = ui::Automation::Peers;
    namespace media = ui::Media;
    using Handler = winrt::Windows::Foundation::EventHandler<Object>;

    void check(bool result, int line)
    {
        if (!result)
        {
            std::fprintf(stderr, "Integration check failed at line %d\n", line);
            throw hresult_error(E_FAIL);
        }
    }
#define CHECK(...) check(!!(__VA_ARGS__), __LINE__)

    void tree()
    {
        controls::Grid a, b;
        controls::Border first, second, container;
        controls::Button button;
        first.Width(28);
        second.Width(64);
        a.DataContext(first);
        b.DataContext(second);
        a.Children().Append(container);
        container.Child(button);
        CHECK(button.DataContext() == first && !button.Parent());
        auto context = ui::FrameworkElement::DataContextProperty();
        button.DataContext(nullptr);
        CHECK(!button.ReadLocalValue(context) && !button.DataContext());
        button.ClearValue(context);
        CHECK(button.DataContext() == first && button.ReadLocalValue(context) == ui::DependencyProperty::UnsetValue());

        auto width = ui::FrameworkElement::WidthProperty();
        {
            controls::ColumnDefinition column;
            ui::Data::Binding length;
            length.Path(ui::PropertyPath(L"Width"));
            length.Source(first);
            ui::Data::BindingOperations::SetBinding(column, controls::ColumnDefinition::WidthProperty(), length);
            CHECK(column.Width().GridUnitType == ui::GridUnitType::Pixel && column.Width().Value == 28);
            first.Width(29);
            CHECK(column.Width().Value == 29);
            column.ClearValue(controls::ColumnDefinition::WidthProperty());
            first.Width(28);
            CHECK(column.Width().GridUnitType == ui::GridUnitType::Star);
        }
        ui::Data::Binding binding;
        binding.Path(ui::PropertyPath(L"Width"));
        binding.Mode(ui::Data::BindingMode::TwoWay);
        binding.FallbackValue(box_value(7.));
        button.SetBinding(width, binding);
        CHECK(button.Width() == 28);
        first.Width(30);
        CHECK(button.Width() == 30);
        button.Width(39);
        CHECK(first.Width() == 39);
        a.Children().Clear();
        CHECK(button.Width() == 7 && !button.DataContext());
        b.Children().Append(container);
        first.Width(84);
        CHECK(button.Width() == 64);
        second.Width(55);
        CHECK(button.Width() == 55);
        button.ClearValue(width);
        second.Width(40);
        CHECK(!button.GetBindingExpression(width) && std::isnan(button.Width()));
        ui::Style style({ L"Microsoft.UI.Xaml.Controls.Button", winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata });
        style.Setters().Append(ui::Setter(width, box_value(24.)));
        button.Style(style);
        CHECK(style.IsSealed() && button.Width() == 24);
        button.Width(48);
        CHECK(button.Width() == 48);
        button.ClearValue(width);
        CHECK(button.Width() == 24);
        auto& node = ui::implementation::UIElement::node(button);
        node.update(descriptor(width), ui::implementation::DependencyObject::Source::Animation, box_value(72.));
        CHECK(button.Width() == 72 && unbox_value<double>(button.GetAnimationBaseValue(width)) == 24);
        node.update(descriptor(width), ui::implementation::DependencyObject::Source::Animation, std::nullopt);
        CHECK(button.Width() == 24);

        auto key = box_value(L"spacing");
        b.Resources().Insert(key, box_value(12.));
        auto height = ui::FrameworkElement::HeightProperty();
        if (auto feature = button.try_as<ui::IFrameworkElementFeature_ExperimentalApi>())
        {
            feature.SetThemeResourceBinding(height, L"spacing");
            std::puts("theme resources via experimental WinRT interface");
        }
        else
        {
            // The Final component deliberately omits the experimental interface.
            // Drive the same resource resolver without exposing it in the ABI.
            get_self<ui::implementation::FrameworkElement>(button.as<ui::FrameworkElement>())->SetThemeResourceBinding(height, L"spacing");
            std::puts("theme resources via internal resolver");
        }
        CHECK(button.Height() == 12);
        auto fill = controls::Control::BackgroundProperty();
        auto color = winrt::Windows::UI::Color{ 255, 41, 52, 63 };
        b.Resources().Insert(box_value(L"color"), box_value(color));
        get_self<ui::implementation::FrameworkElement>(button.as<ui::FrameworkElement>())->SetThemeResourceBinding(fill, L"color");
        auto brush = button.Background().as<media::SolidColorBrush>();
        CHECK(brush.Color() == color);
        b.Resources().Insert(box_value(L"spacing"), box_value(18.));
        CHECK(button.Height() == 18 && button.Background() == brush);
        b.Resources().Remove(key);
        CHECK(std::isnan(button.Height()));

        ui::ResourceDictionary dark, light, merged;
        dark.Insert(key, box_value(20.));
        light.Insert(key, box_value(30.));
        auto themes = b.Resources().ThemeDictionaries();
        b.RequestedTheme(ui::ElementTheme::Dark);
        themes.Insert(box_value(L"Default"), dark);
        CHECK(button.ActualTheme() == ui::ElementTheme::Dark && button.Height() == 20);
        themes.Insert(box_value(L"Light"), light);
        b.RequestedTheme(ui::ElementTheme::Light);
        CHECK(button.ActualTheme() == ui::ElementTheme::Light && button.Height() == 30);
        dark.Insert(key, box_value(22.));
        CHECK(button.Height() == 30);
        container.RequestedTheme(ui::ElementTheme::Dark);
        CHECK(button.ActualTheme() == ui::ElementTheme::Dark && button.Height() == 22);
        merged.Insert(key, box_value(41.));
        b.Resources().MergedDictionaries().Append(merged);
        CHECK(button.Height() == 41);
        merged.Insert(key, box_value(44.));
        CHECK(button.Height() == 44);
        b.Resources().MergedDictionaries().Clear();
        CHECK(button.Height() == 22);
        container.ClearValue(ui::FrameworkElement::RequestedThemeProperty());
        CHECK(button.Height() == 30);
        button.Height(30);
        light.Insert(key, box_value(36.));
        CHECK(button.Height() == 30);
        button.ClearValue(height);
        b.RequestedTheme(ui::ElementTheme::Dark);
        CHECK(std::isnan(button.Height()));
        try { a.Children().Append(button); CHECK(false); }
        catch (hresult_invalid_argument const&) {}
        CHECK(!a.Children().Size() && container.Child() == button);
        auto weak = make_weak(button);
        container.Child(nullptr);
        button = nullptr;
        CHECK(!weak.get());
    }

    void animation_values()
    {
        namespace animation = media::Animation;
        controls::Border target;
        target.Opacity(.75);
        auto opacity = ui::UIElement::OpacityProperty();
        animation::Storyboard story;
        animation::DoubleAnimation fade;
        fade.To(.25);
        fade.Duration(ui::DurationHelper::FromTimeSpan({}));
        animation::Storyboard::SetTarget(fade, target);
        animation::Storyboard::SetTargetProperty(fade, L"Opacity");
        story.Children().Append(fade);
        int completed{};
        story.Completed([&](auto const&, auto const&) { ++completed; });
        story.Begin();
        CHECK(completed == 1 && target.Opacity() == .25);
        CHECK(unbox_value<double>(target.GetAnimationBaseValue(opacity)) == .75);
        CHECK(story.GetCurrentState() == animation::ClockState::Filling);
        story.Stop();
        CHECK(target.Opacity() == .75 && story.GetCurrentState() == animation::ClockState::Stopped);
        animation::TransitionCollection transitions;
        transitions.Append(animation::EntranceThemeTransition());
        target.Transitions(transitions);
        CHECK(target.Transitions().GetAt(0).try_as<animation::EntranceThemeTransition>());
    }

    void visual_transition_tests(auto const& run)
    {
        using Manager = ui::implementation::VisualStateManager;
        using Storyboard = media::Animation::Storyboard;
        struct Rule { int group; wchar_t const* from; wchar_t const* to; };
        struct Query { int group, from, to, expected; };
        auto verify = [](std::initializer_list<Rule> rules, std::initializer_list<Query> queries)
        {
            for (auto [groupIndex, from, to, expected] : queries)
            {
                controls::Button root;
                auto groups = ui::VisualStateManager::GetVisualStateGroups(root);
                for (int index = 0; index < 3; ++index)
                {
                    ui::VisualStateGroup group;
                    for (auto name : { L"State0", L"State1", L"State2" })
                    {
                        ui::VisualState state;
                        get_self<ui::implementation::VisualState>(state)->name = name;
                        group.States().Append(state);
                    }
                    groups.Append(group);
                }

                std::vector<Storyboard> storyboards;
                for (auto const& rule : rules)
                {
                    ui::VisualTransition transition;
                    transition.From(rule.from);
                    transition.To(rule.to);
                    Storyboard storyboard;
                    storyboard.Duration(ui::DurationHelper::FromTimeSpan(std::chrono::seconds(30)));
                    transition.Storyboard(storyboard);
                    groups.GetAt(rule.group).Transitions().Append(transition);
                    storyboards.push_back(storyboard);
                }

                auto group = groups.GetAt(groupIndex);
                auto manager = make_self<Manager>();
                auto before = group.States().GetAt(from);
                CHECK(manager->GoToStateCore(root, root, before.Name(), group, before, false));
                auto after = group.States().GetAt(to);
                CHECK(manager->GoToStateCore(root, root, after.Name(), group, after, true));
                auto data = get_self<ui::implementation::VisualStateGroup>(group);
                auto selected = data->running.get();
                data->stop();
                CHECK(selected == (expected < 0 ? nullptr : storyboards.at(expected)));
            }
        };
#include "animation/VisualTransitionLookupTests.inl"
    }

    void adaptive_qualifier_tests(auto const& run)
    {
        using Manager = ui::implementation::VisualStateManager;
        struct Threshold { wchar_t const* name; double width, height; };
        auto create_group = [](controls::Grid const& root, std::initializer_list<Threshold> thresholds)
        {
            ui::VisualStateGroup group;
            for (auto const& threshold : thresholds)
            {
                ui::VisualState state;
                get_self<ui::implementation::VisualState>(state)->name = threshold.name;
                ui::AdaptiveTrigger trigger;
                trigger.MinWindowWidth(threshold.width);
                trigger.MinWindowHeight(threshold.height);
                state.StateTriggers().Append(trigger);
                group.States().Append(state);
            }
            Manager::GetVisualStateGroups(root).Append(group);
            return group;
        };
        auto expect = [](ui::VisualStateGroup const& group, wchar_t const* name)
        {
            auto current = group.CurrentState();
            CHECK(current && current.Name() == name);
        };

        run(L"adaptive-qualifier-shared-context", [&]
        {
            controls::Grid root;
            auto first = create_group(root, { { L"State1", 100, 0 }, { L"State2", 200, 0 } });
            auto second = create_group(root, { { L"State1", 100, 0 }, { L"State2", 200, 0 } });
            auto empty = create_group(root, {});
            Host host({ 200, 0 });
            host.content(root);
            host.render();
            expect(first, L"State2");
            expect(second, L"State2");
            CHECK(!empty.CurrentState());
            host.resize({ 150, 0 }, 1);
            host.render();
            expect(first, L"State1");
            expect(second, L"State1");
            CHECK(!empty.CurrentState());
        });
        run(L"adaptive-qualifier-min-width", [&]
        {
            controls::Grid root;
            auto group = create_group(root, { { L"State1", 100, 0 }, { L"State2", 200, 0 }, { L"State3", 300, 0 } });
            Host host({ 300, 0 });
            host.content(root);
            host.render();
            expect(group, L"State3");
            host.resize({ 200, 0 }, 1);
            host.render();
            expect(group, L"State2");
        });
        run(L"adaptive-qualifier-min-height", [&]
        {
            controls::Grid root;
            auto group = create_group(root, { { L"State1", 0, 100 }, { L"State2", 0, 200 }, { L"State3", 0, 300 } });
            Host host({ 0, 300 });
            host.content(root);
            host.render();
            expect(group, L"State3");
            host.resize({ 0, 200 }, 1);
            host.render();
            expect(group, L"State2");
        });
        run(L"adaptive-qualifier-width-height", [&]
        {
            controls::Grid root;
            auto group = create_group(root, { { L"State1", 100, 200 }, { L"State2", 100, 300 } });
            Host host({ 100, 500 });
            host.content(root);
            host.render();
            expect(group, L"State2");
        });
    }

    void relative_panel_tests(auto const& run)
    {
        using Panel = controls::RelativePanel;
        using Layout = controls::implementation::RelativePanelLayoutTestAccess;
        constexpr auto infinity = std::numeric_limits<float>::infinity();

        struct FixedChild : controls::implementation::Border
        {
            explicit FixedChild(Size size) : naturalSize(size) {}
            Size measure_core(Size) override { return naturalSize; }
            Size naturalSize;
        };
        struct Scenario
        {
            Panel panel;
            std::vector<Layout::Slot> slots;

            controls::Border add(Size size)
            {
                auto child = make_self<FixedChild>(size).as<controls::Border>();
                panel.Children().Append(child);
                slots.emplace_back();
                return child;
            }
            Size measure(Size available) { return Layout::layout(panel, available, true); }
            void arrange(Rect rect)
            {
                CHECK(rect.X == 0 && rect.Y == 0);
                Layout::layout(panel, { rect.Width, rect.Height }, false, slots);
            }
        };
        auto check_rect = [](Rect actual, Rect expected)
        {
            CHECK(actual.X == expected.X && actual.Y == expected.Y &&
                actual.Width == expected.Width && actual.Height == expected.Height);
        };
#include "layout/RelativePanelTests.inl"
    }

#include "controls/ControlTreeTests.inl"
#include "layout/LayoutRenderingBaseline.inl"
#include "layout/StackPanelRenderingTests.inl"
#include "layout/StackPanelTests.inl"
#include "layout/StackPanelListTests.inl"

    void text_highlight_merge_tests(auto const& run)
    {
        using Color = Windows::UI::Color;
        struct Region { int32_t first, last; size_t brush; };
        constexpr Color foregrounds[]{
            { 255, 255, 0, 0 }, { 255, 0, 128, 0 }, { 255, 0, 0, 255 },
            { 255, 128, 0, 128 }, { 255, 0, 0, 0 },
        };
        constexpr Color backgrounds[]{
            { 255, 255, 224, 224 }, { 255, 224, 255, 224 }, { 255, 224, 224, 255 },
            { 255, 255, 224, 255 }, { 255, 255, 255, 224 },
        };

        auto render = [&](std::initializer_list<Region> regions)
        {
            controls::TextBlock text;
            text.Text(hstring(std::wstring(32, L'M')));
            text.FontFamily(media::FontFamily(L"Consolas"));
            text.FontSize(32);
            for (auto const& region : regions)
            {
                ui::Documents::TextHighlighter entry;
                entry.Foreground(media::SolidColorBrush(foregrounds[region.brush]));
                entry.Background(media::SolidColorBrush(backgrounds[region.brush]));
                entry.Ranges().Append({ region.first, region.last - region.first + 1 });
                text.TextHighlighters().Append(entry);
            }
            Host host({ 1200, 100 });
            host.content(text);
            host.render();
            for (auto const& region : regions)
            {
                for (auto color : { foregrounds[region.brush], backgrounds[region.brush] })
                    CHECK(std::any_of(host.frame.fills.begin(), host.frame.fills.end(),
                        [color](auto const& fill) { return fill.color == color; }));
            }
            auto pixels = std::move(host.frame.pixels);
            host.close();
            CHECK(!pixels.empty());
            return pixels;
        };
        auto verify = [&](std::initializer_list<Region> input, std::initializer_list<Region> expected)
        {
            // The old merge tables specify which pair of brushes owns each range.
            auto reference = render(expected);
            auto actual = render(input);
            CHECK(actual == reference);
        };
#include "text/TextHighlightMergeTests.inl"
    }

    void access_key_parser_tests(auto const& run)
    {
        using AccessKeys = ui::Input::implementation::AccessKeyManager;
        auto verify = [](std::initializer_list<wchar_t const*> inputs, bool expected)
        {
            for (auto input : inputs)
            {
                controls::Button button;
                button.AccessKey(input);
                unsigned displays{};
                auto event = button.AccessKeyDisplayRequested(auto_revoke, [&](auto const& sender, auto const& args)
                {
                    CHECK(CompareStringOrdinal(sender.AccessKey().c_str(), -1, input, -1, TRUE) == CSTR_EQUAL);
                    CHECK(args.PressedKeys().empty());
                    ++displays;
                });
                Host host({ 80, 48 });
                host.content(button);
                AccessKeys::EnterDisplayMode(host.root);
                AccessKeys::ExitDisplayMode();
                host.close();
                if (displays != unsigned(expected))
                    std::fprintf(stderr, "AccessKey '%ls': expected %u display requests, got %u\n",
                        input, unsigned(expected), displays);
                CHECK(displays == unsigned(expected));
            }
        };
#include "input/AccessKeysParserTests.inl"
    }

    void coordinate_space()
    {
        controls::Canvas canvas;
        controls::Border back, front;
        for (auto const& child : { back, front })
        {
            child.Width(24);
            child.Height(20);
            controls::Canvas::SetLeft(child, 8);
            controls::Canvas::SetTop(child, 6);
            canvas.Children().Append(child);
        }
        Host host({ 96, 64 });
        host.content(canvas);
        host.render();
        auto& root = ui::implementation::UIElement::node(canvas);
        CHECK(root.hit(12, 8) == front);
        controls::Canvas::SetZIndex(back, 2);
        CHECK(root.hit(12, 8) == back && canvas.Children().GetAt(0) == back);
        media::CompositeTransform transform;
        transform.ScaleX(2);
        transform.TranslateX(4);
        back.RenderTransform(transform);
        auto relative = back.TransformToVisual(front);
        auto point = relative.TransformPoint({ 5, 2 });
        CHECK(point.X == 14 && point.Y == 2);
        CHECK(relative.Inverse().TransformPoint(point).X == 5);
        CHECK(root.hit(10, 8) == front && root.hit(48, 8) == back);
        media::Media3D::CompositeTransform3D spatial;
        CHECK(spatial.ScaleX() == 1 && spatial.ScaleY() == 1 && spatial.ScaleZ() == 1);
        spatial.TranslateX(3);
        back.Transform3D(spatial);
        CHECK(back.TransformToVisual(front).TransformPoint({ 5, 2 }).X == 17);
        media::PlaneProjection projection;
        projection.GlobalOffsetX(2);
        back.Projection(projection);
        CHECK(back.TransformToVisual(front).TransformPoint({ 5, 2 }).X == 19);
        CHECK(projection.ProjectionMatrix().OffsetX == 2);
        host.close();
    }

    void bitmap_layout()
    {
        namespace imaging = media::Imaging;
        imaging::WriteableBitmap bitmap(2, 1);
        CHECK(bitmap.PixelWidth() == 2 && bitmap.PixelHeight() == 1 && bitmap.PixelBuffer().Length() == 8);
        auto fill = [&](uint32_t color)
        {
            auto buffer = bitmap.PixelBuffer();
            std::fill_n(reinterpret_cast<uint32_t*>(buffer.data()), 2, color);
            bitmap.Invalidate();
        };
        fill(0xffff0000);
        controls::Image image;
        int opened{};
        auto token = image.ImageOpened([&](auto const& sender, auto const& args)
        {
            CHECK(sender == image && args.OriginalSource() == image);
            ++opened;
        });
        image.Source(bitmap);
        Host host({ 40, 40 });
        host.content(image);
        host.render();
        auto center = [&] { return host.frame.pixels[20 * 40 + 20]; };
        CHECK(opened == 1 && center() == 0xffff0000 && host.frame.pixels.front() == 0);
        fill(0xff00ff00);
        CHECK(host.dirty);
        host.render();
        CHECK(opened == 1 && center() == 0xff00ff00);

        // One blue 24-bit BMP pixel, including its row padding.
        uint8_t bytes[58]{ 'B', 'M', 58 };
        bytes[10] = 54;
        bytes[14] = 40;
        bytes[18] = bytes[22] = bytes[26] = 1;
        bytes[28] = 24;
        bytes[54] = 255;
        com_ptr<IStream> input;
        check_hresult(CreateStreamOnHGlobal(nullptr, true, input.put()));
        check_hresult(input->Write(bytes, sizeof(bytes), nullptr));
        check_hresult(input->Seek({}, STREAM_SEEK_SET, nullptr));
        winrt::Windows::Storage::Streams::IRandomAccessStream source{ nullptr };
        check_hresult(CreateRandomAccessStreamOverStream(input.get(), BSOS_DEFAULT, guid_of<decltype(source)>(), put_abi(source)));
        imaging::WriteableBitmap decoded(2, 2);
        decoded.SetSource(source);
        CHECK(decoded.PixelWidth() == 1 && decoded.PixelHeight() == 1);
        image.Source(decoded);
        host.render();
        CHECK(opened == 2 && center() == 0xff0000ff);
        fill(0xff000000);
        CHECK(!host.dirty);
        image.ImageOpened(token);
    }

    void xaml_literal_compatibility()
    {
        using ui::Markup::XamlBindingHelper;
        using ui::Markup::XamlReader;
        using winrt::Windows::Foundation::Uri;
        using media::Animation::ClockState;
        using media::Imaging::BitmapImage;

        auto grid = XamlReader::Load(L"<Grid xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' CompositeMode='DestInvert' />")
            .as<controls::Grid>();
        CHECK(static_cast<int>(grid.CompositeMode()) == 3);
        auto clock = XamlBindingHelper::ConvertValue(xaml_typename<ClockState>(), box_value(hstring(L"NotStarted")));
        CHECK(static_cast<int>(unbox_value<ClockState>(clock)) == 3);

        for (auto invalid : { L"Assets/item.png", L"/Assets/item.png", L"" })
        {
            try
            {
                (void)XamlBindingHelper::ConvertValue(xaml_typename<Uri>(), box_value(hstring(invalid)));
                CHECK(false);
            }
            catch (hresult_error const& error) { CHECK(error.code() == E_INVALIDARG); }
        }
        auto absolute = XamlBindingHelper::ConvertValue(xaml_typename<Uri>(), box_value(hstring(L"ms-appx:///Assets/item.png")));
        CHECK(absolute.as<Uri>().AbsoluteUri() == L"ms-appx:///Assets/item.png");

        auto image = [](wchar_t const* source)
        {
            return XamlReader::Load(hstring(L"<Image xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' Source='" +
                std::wstring(source) + L"' />")).as<controls::Image>();
        };
        for (auto relative : { L"Assets/item.png", L"/Assets/item.png" })
        {
            auto parsed = image(relative);
            CHECK(!parsed.BaseUri());
            CHECK(parsed.Source().as<BitmapImage>().UriSource().AbsoluteUri() == L"ms-resource:///Files/Assets/item.png");
        }
        auto parsed = image(L"ms-appx:///Assets/item.png");
        CHECK(!parsed.BaseUri());
        CHECK(parsed.Source().as<BitmapImage>().UriSource().AbsoluteUri() == L"ms-appx:///Assets/item.png");
        CHECK(!image(L"").Source());
        CHECK(!XamlReader::Load(L"<Image xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation'><Image.Source></Image.Source></Image>")
            .as<controls::Image>().Source());

        // Verify decoding from a loose file through both the resource URI and the explicit application URI.
        for (auto source : { L"fixtures/XamlLiteralImage.bmp", L"ms-appx:///fixtures/XamlLiteralImage.bmp" })
        {
            auto bitmap = image(source).Source().as<BitmapImage>();
            auto deadline = GetTickCount64() + 5000;
            while (bitmap.PixelWidth() == 0 && GetTickCount64() < deadline)
            {
                MsgWaitForMultipleObjectsEx(0, nullptr, 10, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
                MSG message{};
                while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
                {
                    TranslateMessage(&message);
                    DispatchMessageW(&message);
                }
            }
            CHECK(bitmap.PixelWidth() == 1 && bitmap.PixelHeight() == 1);
        }
    }

    void binding_helper_setter_tests(auto const& run)
    {
        using Helper = ui::Markup::XamlBindingHelper;
        namespace wf = winrt::Windows::Foundation;

        struct Page : controls::PageT<Page, ui::Markup::IComponentConnector>
        {
            controls::Grid connected{ nullptr };
            void Connect(int32_t id, wf::IInspectable const& target)
            {
                if (id != 100) return;
                connected = target.as<controls::Grid>();
                Helper::SetPropertyFromString(target, ui::FrameworkElement::NameProperty(), L"NewName");
            }
            ui::Markup::IComponentConnector GetBindingConnector(int32_t, wf::IInspectable const&) { return nullptr; }
        };
        auto load = []
        {
            auto instance = make_self<Page>();
            auto page = instance.as<controls::Page>();
            ui::Application::LoadComponent(page, wf::Uri(L"ms-appx:///fixtures/XamlBindingHelperSetters.xaml"));
            auto grid = page.FindName(L"NewName").try_as<controls::Grid>();
            CHECK(grid && grid == instance->connected && grid.Width() == 50 && grid.Height() == 50);
            return page;
        };
        auto rejects = [](auto operation)
        {
            try { operation(); }
            catch (hresult_error const&) { return; }
            CHECK(false);
        };
        run(L"binding-setter-connected-height", [&]
        {
            auto page = load();
            auto grid = page.FindName(L"NewName").as<controls::Grid>();
            Helper::SetPropertyFromDouble(grid, ui::FrameworkElement::HeightProperty(), 300);
            CHECK(grid.Height() == 300);
        });
        run(L"binding-setter-reject-brush-string", [&]
        {
            auto page = load();
            auto grid = page.FindName(L"NewName").as<controls::Grid>();
            rejects([&] { Helper::SetPropertyFromString(grid, controls::Panel::BackgroundProperty(), L"Blue"); });
        });
        run(L"binding-setter-background-object", [&]
        {
            auto page = load();
            auto grid = page.FindName(L"NewName").as<controls::Grid>();
            CHECK(grid.Background().as<media::SolidColorBrush>().Color() == Windows::UI::Color{ 255, 255, 255, 0 });
            auto blue = Windows::UI::Color{ 255, 0, 0, 255 };
            Helper::SetPropertyFromObject(grid, controls::Panel::BackgroundProperty(), media::SolidColorBrush(blue));
            CHECK(grid.Background().as<media::SolidColorBrush>().Color() == blue);
        });
        run(L"binding-setter-thickness", [&]
        {
            auto page = load();
            auto grid = page.FindName(L"NewName").as<controls::Grid>();
            ui::Setter setter;
            ui::Thickness expected{ 10, 20, 30, 40 };
            Helper::SetPropertyFromThickness(setter, ui::Setter::ValueProperty(), expected);
            grid.SetValue(ui::FrameworkElement::MarginProperty(), setter.Value());
            auto actual = grid.Margin();
            CHECK(actual.Left == 10 && actual.Top == 20 && actual.Right == 30 && actual.Bottom == 40);
        });
        run(L"binding-setter-corner-radius", [&]
        {
            auto page = load();
            controls::Border border;
            ui::Setter setter;
            ui::CornerRadius expected{ 5, 10, 15, 20 };
            Helper::SetPropertyFromCornerRadius(setter, ui::Setter::ValueProperty(), expected);
            border.SetValue(controls::Border::CornerRadiusProperty(), setter.Value());
            auto actual = border.CornerRadius();
            CHECK(actual.TopLeft == 5 && actual.TopRight == 10 && actual.BottomRight == 15 && actual.BottomLeft == 20);
        });
        run(L"binding-setter-color", [&]
        {
            auto page = load();
            media::SolidColorBrush brush({ 255, 255, 0, 0 });
            ui::Setter setter;
            auto green = Windows::UI::Color{ 255, 0, 128, 0 };
            Helper::SetPropertyFromColor(setter, ui::Setter::ValueProperty(), green);
            brush.SetValue(media::SolidColorBrush::ColorProperty(), setter.Value());
            CHECK(brush.Color() == green);
        });
        run(L"binding-setter-typed-object-values", [&]
        {
            using Type = wf::PropertyType;
            controls::Border target;
            auto tag = ui::FrameworkElement::TagProperty();
            auto read = [&] { return target.Tag().as<wf::IPropertyValue>(); };
            auto integral = [](wf::IPropertyValue const& value) -> uint64_t
            {
                switch (value.Type())
                {
                case Type::UInt8: return value.GetUInt8();
                case Type::UInt16: return value.GetUInt16();
                case Type::UInt32: return value.GetUInt32();
                case Type::UInt64: return value.GetUInt64();
                case Type::Int16: CHECK(value.GetInt16() >= 0); return value.GetInt16();
                case Type::Int32: CHECK(value.GetInt32() >= 0); return value.GetInt32();
                case Type::Int64: CHECK(value.GetInt64() >= 0); return value.GetInt64();
                default: CHECK(false); return 0;
                }
            };
            Helper::SetPropertyFromInt64(target, tag, -5000000000ll);
            CHECK(read().Type() == Type::Int64 && read().GetInt64() == -5000000000ll);
            for (auto input : { 5000000000ull, 0x7fffffffffffffffull })
            {
                Helper::SetPropertyFromUInt64(target, tag, input);
                CHECK(integral(read()) == input);
            }
            Helper::SetPropertyFromInt32(target, tag, -3);
            CHECK(read().Type() == Type::Int32 && read().GetInt32() == -3);
            for (auto input : { 7u, 0x7fffffffu })
            {
                Helper::SetPropertyFromUInt32(target, tag, input);
                CHECK(integral(read()) == input);
            }
            for (bool input : { true, false })
            {
                Helper::SetPropertyFromBoolean(target, tag, input);
                CHECK(read().Type() == Type::Boolean && read().GetBoolean() == input);
            }
            for (auto input : { 1.5f, -0.25f })
            {
                Helper::SetPropertyFromSingle(target, tag, input);
                auto value = read();
                CHECK(value.Type() == Type::Single || value.Type() == Type::Double);
                CHECK((value.Type() == Type::Single ? value.GetSingle() : value.GetDouble()) == input);
            }
            Helper::SetPropertyFromTimeSpan(target, tag, wf::TimeSpan{ 12345678 });
            CHECK(read().Type() == Type::TimeSpan && read().GetTimeSpan().count() == 12345678);
            Helper::SetPropertyFromDateTime(target, tag, wf::DateTime{ wf::TimeSpan{ 132000000000000001ll } });
            CHECK(read().Type() == Type::DateTime && read().GetDateTime().time_since_epoch().count() == 132000000000000001ll);
            Helper::SetPropertyFromPoint(target, tag, { 1.5f, -2.0f });
            CHECK(read().Type() == Type::Point && read().GetPoint().X == 1.5f && read().GetPoint().Y == -2.0f);
            Helper::SetPropertyFromSize(target, tag, { 3.0f, 4.5f });
            CHECK(read().Type() == Type::Size && read().GetSize().Width == 3.0f && read().GetSize().Height == 4.5f);
            Helper::SetPropertyFromRect(target, tag, { 1, 2, 3, 4 });
            CHECK(read().Type() == Type::Rect);
            auto rect = read().GetRect();
            CHECK(rect.X == 1 && rect.Y == 2 && rect.Width == 3 && rect.Height == 4);
            constexpr auto address = L"http://www.example.com/path?query=1";
            wf::Uri uri(address);
            Helper::SetPropertyFromUri(target, tag, uri);
            auto boxedUri = target.Tag().try_as<wf::Uri>();
            CHECK((boxedUri ? boxedUri.AbsoluteUri() : unbox_value<hstring>(target.Tag())) == address);
            controls::HyperlinkButton button;
            Helper::SetPropertyFromUri(button, controls::HyperlinkButton::NavigateUriProperty(), uri);
            CHECK(button.NavigateUri() && button.NavigateUri().AbsoluteUri() == address);
            rejects([&] { Helper::SetPropertyFromUri(target, tag, nullptr); });
        });
    }

    void color_conversion_tests(auto const& run)
    {
        using Color = winrt::Windows::UI::Color;
        auto convert = [](wchar_t const* text)
        {
            return unbox_value<Color>(ui::Markup::XamlBindingHelper::ConvertValue(
                xaml_typename<Color>(), box_value(hstring(text))));
        };

        run(L"color-known-names", [&]
        {
            struct NamedColor { wchar_t const* name; uint32_t argb; };
            constexpr NamedColor colors[]{
#include "markup/KnownColorExpectations.inl"
            };
            for (auto const& [name, expected] : colors)
            {
                auto color = convert(name);
                auto actual = (uint32_t(color.A) << 24) | (uint32_t(color.R) << 16) |
                    (uint32_t(color.G) << 8) | color.B;
                if (actual != expected)
                    std::fprintf(stderr, "Color %ls: expected %#010x, got %#010x\n", name, expected, actual);
                CHECK(actual == expected);
            }
        });
        run(L"color-unknown-name", [&]
        {
            try { (void)convert(L"Foo"); }
            catch (hresult_error const& error)
            {
                CHECK(error.code() == E_UNEXPECTED);
                return;
            }
            CHECK(false);
        });
        run(L"color-trailing-spaces", [&] { (void)convert(L"White   "); });
        run(L"color-leading-spaces", [&] { (void)convert(L"   White"); });
        run(L"color-surrounding-spaces", [&] { (void)convert(L"   White   "); });
    }

    void platform_enum_markup()
    {
        using ui::Markup::XamlBindingHelper;
        using ui::Markup::XamlReader;
        namespace text = Windows::UI::Text;
        namespace keys = Windows::System;

        auto check_value = []<typename T>(wchar_t const* literal, T expected)
        {
            auto value = XamlBindingHelper::ConvertValue(xaml_typename<T>(), box_value(hstring(literal)));
            CHECK(unbox_value<T>(value) == expected);
        };
        using Operation = Windows::ApplicationModel::DataTransfer::DataPackageOperation;
        check_value(L"DataPackageOperation_Copy, DataPackageOperation_Move", Operation::Copy | Operation::Move);
        check_value(L"DataPackageOperation_NewTarget", Operation::NewTarget);
        check_value(L"Pen", Windows::Devices::Input::PointerDeviceType::Pen);
        check_value(L"ItemInserted", Windows::Foundation::Collections::CollectionChange::ItemInserted);
        check_value(L"Monday", Windows::Globalization::DayOfWeek::Monday);
        check_value(L"Video", Windows::Media::Playback::FailedMediaStreamKind::Video);
        check_value(L"S", keys::VirtualKey::S);
        check_value(L"Control, Shift", keys::VirtualKeyModifiers::Control | keys::VirtualKeyModifiers::Shift);
        check_value(L"Hand", Windows::UI::Core::CoreCursorType::Hand);
        check_value(L"Started", Windows::UI::Input::HoldingState::Started);
        check_value(L"Medium", text::FontStretch::Normal);
        check_value(L"  italic  ", text::FontStyle::Italic);
        check_value(L"Underline Strikethrough", text::TextDecorations::Underline | text::TextDecorations::Strikethrough);
        check_value(L"Custom", Windows::UI::Xaml::Interop::TypeKind::Custom);
        try
        {
            (void)XamlBindingHelper::ConvertValue(xaml_typename<keys::VirtualKeyModifiers>(), box_value(hstring(L"Control,,Shift")));
            CHECK(false);
        }
        catch (hresult_error const& error) { CHECK(error.code() == E_INVALIDARG); }

        auto accelerator = XamlReader::Load(
            L"<KeyboardAccelerator xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' Key='S' Modifiers='Control, Shift' />")
            .as<ui::Input::KeyboardAccelerator>();
        CHECK(accelerator.Key() == keys::VirtualKey::S);
        CHECK(accelerator.Modifiers() == (keys::VirtualKeyModifiers::Control | keys::VirtualKeyModifiers::Shift));

        controls::TextBlock block;
        ui::Application::LoadComponent(block, Windows::Foundation::Uri(L"ms-appx:///fixtures/PlatformEnumValues.xaml"),
            controls::Primitives::ComponentResourceLocation::Application);
        CHECK(block.FontStyle() == text::FontStyle::Italic);
        CHECK(block.FontStretch() == text::FontStretch::Expanded);
        CHECK(block.TextDecorations() == text::TextDecorations::Underline);
    }

    void text_layout()
    {
        controls::TextBlock text;
        text.Text(L"WinUI DirectWrite");
        text.FontSize(18);
        text.Padding({ 3, 2, 3, 2 });
        text.Foreground(media::SolidColorBrush({ 255, 0, 90, 160 }));
        text.TextTrimming(ui::TextTrimming::CharacterEllipsis);
        std::vector<bool> changes;
        auto token = text.IsTextTrimmedChanged([&](auto const& sender, auto const& args)
        {
            CHECK(sender == text && args);
            changes.push_back(sender.IsTextTrimmed());
        });
        Host host({ 64, 42 });
        host.content(text);
        host.render();
        CHECK(text.BaselineOffset() > 2 && text.DesiredSize().Height > text.BaselineOffset());
        CHECK(text.IsTextTrimmed() && changes.size() == 1 && changes[0]);
        CHECK(std::any_of(host.frame.pixels.begin(), host.frame.pixels.end(), [](auto pixel) { return pixel != 0; }));
        auto single = text.DesiredSize().Height;
        host.resize({ 300, 42 }, 1);
        host.render();
        CHECK(!text.IsTextTrimmed() && changes.size() == 2 && !changes[1]);
        text.IsTextTrimmedChanged(token);
        text.TextWrapping(ui::TextWrapping::Wrap);
        host.resize({ 72, 180 }, 1);
        host.render();
        CHECK(text.DesiredSize().Height > single);
        text.MaxLines(1);
        host.render();
        CHECK(text.IsTextTrimmed() && text.DesiredSize().Height <= single);
    }

    void panel_layout()
    {
        controls::StackPanel stack;
        controls::Border first, second, hidden;
        first.Height(16);
        second.Height(20);
        hidden.Visibility(ui::Visibility::Collapsed);
        stack.Spacing(4);
        stack.Children().Append(first);
        stack.Children().Append(hidden);
        stack.Children().Append(second);
        stack.Measure({ 120, 100 });
        CHECK(stack.DesiredSize().Height == 40);
        stack.Arrange({ 0, 0, 120, 100 });
        CHECK(second.ActualOffset().y == 20);
        using Info = controls::Primitives::LayoutInformation;
        CHECK(Info::GetAvailableSize(stack).Width == 120 && Info::GetAvailableSize(stack).Height == 100);
        auto slot = Info::GetLayoutSlot(second);
        CHECK(slot.X == 0 && slot.Y == 20 && slot.Width == 120 && slot.Height == 20);

        using Axis = controls::Orientation;
        using Alignment = controls::Primitives::SnapPointsAlignment;
        int32_t before{}, after{};
        stack.GetInsertionIndexes({ 0, 5 }, before, after);
        CHECK(before == -1 && after == 0);
        stack.GetInsertionIndexes({ 0, 25 }, before, after);
        CHECK(before == 1 && after == 2);
        stack.GetInsertionIndexes({ 0, 65 }, before, after);
        CHECK(before == 2 && after == -1);

        CHECK(!stack.AreVerticalSnapPointsRegular() && !stack.AreHorizontalSnapPointsRegular());
        CHECK(stack.GetIrregularSnapPoints(Axis::Horizontal, Alignment::Near).Size() == 0);
        auto points = stack.GetIrregularSnapPoints(Axis::Vertical, Alignment::Center);
        CHECK(points.Size() == 3 && points.GetAt(0) == 8 && points.GetAt(1) == 16 && points.GetAt(2) == 26);
        int changes{};
        auto token = stack.VerticalSnapPointsChanged([&](Object const& sender, Object const& args)
        {
            CHECK(sender == stack && args);
            ++changes;
        });
        stack.AreScrollSnapPointsRegular(true);
        CHECK(changes == 1 && stack.AreVerticalSnapPointsRegular() && !stack.AreHorizontalSnapPointsRegular());
        float offset{};
        CHECK(stack.GetRegularSnapPoints(Axis::Vertical, Alignment::Center, offset) == 16 && offset == 8);
        first.Height(18);
        stack.Measure({ 120, 100 });
        stack.Arrange({ 0, 0, 120, 100 });
        CHECK(changes == 2);
        stack.AreScrollSnapPointsRegular(false);
        CHECK(changes == 2);
        stack.VerticalSnapPointsChanged(token);
        controls::SplitView split;
        split.Pane(stack);
        controls::Border content;
        split.Content(content);
        split.DisplayMode(controls::SplitViewDisplayMode::CompactInline);
        split.OpenPaneLength(60);
        split.CompactPaneLength(16);
        auto settings = split.TemplateSettings();
        split.Measure({ 120, 100 });
        split.Arrange({ 0, 0, 120, 100 });
        CHECK(content.ActualWidth() == 104 && stack.ActualWidth() == 16);
        split.IsPaneOpen(true);
        split.OpenPaneLength(64);
        split.Measure({ 120, 100 });
        split.Arrange({ 0, 0, 120, 100 });
        CHECK(content.ActualWidth() == 56 && content.ActualOffset().x == 64 && stack.ActualWidth() == 64);
        CHECK(split.TemplateSettings() == settings && settings.OpenPaneLengthMinusCompactLength() == 48);
        split.Pane(nullptr);
        split.Content(nullptr);
    }

    void layout()
    {
        controls::Grid grid;
        controls::ColumnDefinition fixed, rest;
        fixed.Width({ 20, ui::GridUnitType::Pixel });
        grid.ColumnDefinitions().Append(fixed);
        grid.ColumnDefinitions().Append(rest);
        grid.ColumnSpacing(4);
        controls::Border border;
        border.BorderThickness({ 1, 1, 1, 1 });
        border.BorderBrush(media::SolidColorBrush({ 255, 255, 0, 0 }));
        border.Background(media::SolidColorBrush({ 255, 0, 150, 0 }));
        grid.Children().Append(border);
        controls::Grid::SetColumn(border, 1);
        CHECK(controls::Grid::GetColumnSpan(border) == 1 && controls::Grid::GetRowSpan(border) == 1);
        Host host({ 80, 50 });
        host.content(grid);
        host.render();
        CHECK(border.Parent() == grid && border.XamlRoot() == host.root && border.IsLoaded());
        CHECK(fixed.ActualWidth() == 20 && rest.ActualWidth() == 56);
        CHECK(border.ActualWidth() == 56 && border.ActualOffset().x == 24);
        CHECK(host.frame.pixels[23] == 0 && host.frame.pixels[24] == 0xffff0000);
        CHECK(host.frame.pixels[80 + 25] == 0xff009600);
        auto brush = border.Background().as<media::SolidColorBrush>();
        brush.Color({ 255, 0, 0, 240 });
        CHECK(host.dirty);
        host.render();
        CHECK(host.frame.pixels[80 + 25] == 0xff0000f0);
        border.Background(nullptr);
        host.render();
        brush.Opacity(.3);
        CHECK(!host.dirty);
        fixed.Width({ 30, ui::GridUnitType::Pixel });
        CHECK(host.dirty);
        host.render();
        CHECK(border.ActualWidth() == 46);
        int changes{};
        auto token = host.root.Changed([&](auto const& root, auto const& args)
        {
            CHECK(root == host.root && args);
            ++changes;
        });
        host.resize({ 100, 60 }, 1.5);
        host.root.Changed(token);
        CHECK(changes == 1);
        host.render();
        CHECK(host.frame.width == 150 && host.frame.height == 90 && border.ActualWidth() == 66);
        host.close();
        CHECK(!border.Parent() && !border.XamlRoot() && !border.IsLoaded());
    }

    void binding_path()
    {
        auto values = single_threaded_observable_vector<Object>();
        controls::Border target, a, b;
        a.Width(10);
        b.Width(25);
        ui::Data::Binding binding;
        binding.Source(values);
        binding.Mode(ui::Data::BindingMode::TwoWay);
        binding.Path(ui::PropertyPath(L"[0].Width"));
        binding.FallbackValue(box_value(13.));
        auto width = ui::FrameworkElement::WidthProperty();
        target.SetBinding(width, binding);
        CHECK(target.Width() == 13);
        values.Append(a);
        CHECK(target.Width() == 10);
        target.Width(21);
        CHECK(a.Width() == 21);
        values.SetAt(0, b);
        a.Width(44);
        CHECK(target.Width() == 25);
        b.Width(58);
        CHECK(target.Width() == 58);
        values.Clear();
        CHECK(target.Width() == 13);
        target.Width(45);
        CHECK(!values.Size() && b.Width() == 58);
        values.Append(a);
        CHECK(target.Width() == 44);
        target.ClearValue(width);
        values.Clear();
        CHECK(std::isnan(target.Width()));
    }

    void device_recreation()
    {
        Host a({ 12, 8 }), b({ 12, 8 });
        controls::Border left, right;
        media::SolidColorBrush color({ 255, 240, 0, 0 });
        left.Background(color);
        media::AcrylicBrush background;
        background.AlwaysUseFallback(true);
        background.FallbackColor({ 255, 0, 86, 0 });
        right.Background(background);
        a.content(left);
        b.content(right);
        int sizes{}, changes{};
        auto sizeToken = left.SizeChanged([&](auto const&, auto const&) { ++sizes; });
        auto changeToken = color.RegisterPropertyChangedCallback(media::SolidColorBrush::ColorProperty(),
            [&](auto const&, auto const&) { ++changes; });
        a.render();
        b.render();
        auto old = a.frame.device;
        CHECK(old && b.frame.device == old && sizes == 1 && changes == 0);
        CHECK(a.frame.pixels[0] == 0xfff00000 && b.frame.pixels[0] == 0xff005600);
        a.frame.discard_device();
        b.invalidate();
        b.render();
        CHECK(b.frame.device && b.frame.device != old && b.frame.pixels[0] == 0xff005600);
        CHECK(left.Background() == color && left.XamlRoot() == a.root);
        color.Color({ 255, 20, 40, 60 });
        CHECK(a.dirty && !b.dirty);
        a.render();
        CHECK(a.frame.device == b.frame.device && a.frame.pixels[0] == 0xff14283c);
        CHECK(sizes == 1 && changes == 1);
        background.FallbackColor({ 255, 11, 22, 33 });
        CHECK(!a.dirty && b.dirty);
        left.SizeChanged(sizeToken);
        color.UnregisterPropertyChangedCallback(media::SolidColorBrush::ColorProperty(), changeToken);
    }

    ui::FrameworkElement load_fixture(char const* file)
    {
        std::ifstream stream(file, std::ios::binary);
        CHECK(stream.is_open());
        std::string markup(std::istreambuf_iterator<char>{ stream }, {});
        if (markup.starts_with("\xef\xbb\xbf")) markup.erase(0, 3);
        return ui::Markup::XamlReader::Load(to_hstring(markup)).as<ui::FrameworkElement>();
    }

#include "layout/GridTests.inl"
#include "layout/GridRenderingTests.inl"
#include "controls/ContentPresenterTests.inl"

    void grid_definition_markup()
    {
        using Unit = ui::GridUnitType;
        auto grid = ui::Markup::XamlReader::Load(LR"(
            <Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                  ColumnDefinitions="100, Auto, *">
                <Grid.RowDefinitions>25, 2*</Grid.RowDefinitions>
            </Grid>)").as<controls::Grid>();
        auto columns = grid.ColumnDefinitions();
        auto rows = grid.RowDefinitions();
        CHECK(columns.Size() == 3 && rows.Size() == 2);
        CHECK(columns.GetAt(0).Width() == ui::GridLength{ 100., Unit::Pixel });
        CHECK(columns.GetAt(1).Width() == ui::GridLength{ 1., Unit::Auto });
        CHECK(columns.GetAt(2).Width() == ui::GridLength{ 1., Unit::Star });
        CHECK(rows.GetAt(0).Height() == ui::GridLength{ 25., Unit::Pixel });
        CHECK(rows.GetAt(1).Height() == ui::GridLength{ 2., Unit::Star });

        auto withBlank = ui::Markup::XamlReader::Load(LR"(
            <Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                  ColumnDefinitions="100px, "/>)").as<controls::Grid>();
        CHECK(withBlank.ColumnDefinitions().Size() == 2);
        CHECK(withBlank.ColumnDefinitions().GetAt(0).Width() == ui::GridLength{ 100., Unit::Pixel });
        CHECK(withBlank.ColumnDefinitions().GetAt(1).Width() == ui::GridLength{ 1., Unit::Pixel });

        for (auto markup : {
            LR"(<Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" ColumnDefinitions="100,"/>)",
            LR"(<Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" ColumnDefinitions="100"><Grid.ColumnDefinitions><ColumnDefinition Width="30"/></Grid.ColumnDefinitions></Grid>)",
            LR"(<ListView xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" Items="'Hello', 'world'"/>)" })
        {
            hresult result{};
            try { ui::Markup::XamlReader::Load(markup); }
            catch (hresult_error const& error) { result = error.code(); }
            CHECK(static_cast<uint32_t>(result) == 0x802B000A);
        }
    }

    void transform_collection_markup()
    {
        auto check_transforms = [](media::TransformCollection const& items, std::initializer_list<Windows::Foundation::Point> offsets)
        {
            CHECK(items.Size() == offsets.size());
            uint32_t index{};
            for (auto offset : offsets)
                CHECK(items.GetAt(index++).as<media::MatrixTransform>().Matrix() ==
                    media::Matrix{ 1., 0., 0., 1., offset.X, offset.Y });
        };

        auto from_attribute = [](std::wstring_view text)
        {
            auto markup = std::wstring(LR"(<TransformGroup xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation" Children=")") +
                std::wstring(text) + L"\"/>";
            return ui::Markup::XamlReader::Load(hstring(markup)).as<media::TransformGroup>().Children();
        };
        check_transforms(from_attribute(L"1 0 0 1 5 0,1 0 0 1 0 7,Identity"), { { 5, 0 }, { 0, 7 }, { 0, 0 } });
        check_transforms(from_attribute(L"1 0 0 1 3 4"), { { 3, 4 } });
        check_transforms(from_attribute(L"'1,0,0,1,5,0',&quot;1,0,0,1,0,7&quot;"), { { 5, 0 }, { 0, 7 } });
        check_transforms(from_attribute(L"'1 0 0 1 2 0 [x]',1 0 0 1 0 3"), { { 2, 0 }, { 0, 3 } });
        check_transforms(from_attribute(LR"(1\,0\,0\,1\,9\,0)"), { { 9, 0 } });
        check_transforms(from_attribute(L"  1 0 0 1 5 0  ,&#9;Identity&#9;"), { { 5, 0 }, { 0, 0 } });

        auto group = ui::Markup::XamlReader::Load(LR"(
            <TransformGroup xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation">
                <TransformGroup.Children>1 0 0 1 5 0,Identity</TransformGroup.Children>
            </TransformGroup>)").as<media::TransformGroup>();
        check_transforms(group.Children(), { { 5, 0 }, { 0, 0 } });

        for (auto invalid : { L"Identity,'Identity", L"Identity,,Identity", L"'Identity',", LR"(Identity\)", L"" })
        {
            hresult result{};
            try { from_attribute(invalid); }
            catch (hresult_error const& error) { result = error.code(); }
            CHECK(static_cast<uint32_t>(result) == 0x802B000A);
        }

        controls::Page page;
        ui::Application::LoadComponent(page,
            Windows::Foundation::Uri(L"ms-appx:///fixtures/TransformCollectionShorthand.xaml"));
        auto text = page.Content().as<controls::TextBlock>();
        check_transforms(text.RenderTransform().as<media::TransformGroup>().Children(), { { 5, 0 }, { 0, 7 }, { 0, 0 } });
    }

    void path_fixture()
    {
        auto panel = load_fixture("fixtures/Path.xaml").as<controls::StackPanel>();
        auto shape = panel.Children().GetAt(0).as<ui::Shapes::Path>();
        auto bounds = shape.Data().Bounds();
        CHECK(bounds.X == 0 && bounds.Y == 0 && bounds.Width == 1 && bounds.Height == 1);

        Host host({ 64, 64 });
        host.content(panel);
        host.render();
        auto pixel = [&](size_t x, size_t y) { return host.frame.pixels.at(y * 64 + x); };
        CHECK(pixel(27, 20) == 0xffff0000 && pixel(36, 29) == 0xffff0000);
        CHECK(pixel(26, 20) != 0xffff0000 && pixel(37, 29) != 0xffff0000);
    }

    void nested_style_fixture()
    {
        auto panel = load_fixture("fixtures/StyleNestedInStyle.xaml").as<controls::StackPanel>();
        CHECK(panel.Children().Size() == 2);
        Host host({ 200, 200 });
        host.content(panel);
        host.render();
        auto check_container_style = [&](uint32_t index, Windows::UI::Color expected)
        {
            auto list = panel.Children().GetAt(index).as<controls::ListView>();
            auto style = list.ItemContainerStyle();
            CHECK(style && style.Setters().Size() == 1);
            auto setter = style.Setters().GetAt(0).as<ui::Setter>();
            CHECK(setter.Property() == controls::Control::BackgroundProperty());
            CHECK(setter.Value().as<media::SolidColorBrush>().Color() == expected);
        };
        check_container_style(0, { 255, 0, 0, 255 });
        check_container_style(1, { 255, 255, 0, 0 });
    }

    void hit_test_fixture()
    {
        auto grid = load_fixture("fixtures/GridAndStackPanel.xaml").as<controls::Grid>();
        auto child = grid.FindName(L"ChildStackPanel").as<controls::StackPanel>();
        Host host({ 500, 500 });
        host.content(grid);
        host.render();

        auto hits = media::VisualTreeHelper::FindElementsInHostCoordinates(Point{ 51, 51 }, grid);
        CHECK(std::find(hits.begin(), hits.end(), child) != hits.end());
        auto outside = media::VisualTreeHelper::FindElementsInHostCoordinates(Point{ 49, 49 }, grid);
        CHECK(std::find(outside.begin(), outside.end(), child) == outside.end());
    }

    void easing_samples()
    {
        namespace animation = media::Animation;
        using animation::EasingMode;
        struct Sample { double time, in, out, inOut; };
        auto verify = [](char const* name, auto const& easing, std::initializer_list<Sample> samples)
        {
            CHECK(easing.EasingMode() == EasingMode::EaseOut);
            for (auto const& sample : samples)
            {
                for (auto [mode, expected] : { std::pair{ EasingMode::EaseIn, sample.in },
                    std::pair{ EasingMode::EaseOut, sample.out }, std::pair{ EasingMode::EaseInOut, sample.inOut } })
                {
                    easing.EasingMode(mode);
                    auto actual = easing.Ease(sample.time);
                    if (!(std::abs(expected - actual) < 0.00001))
                    {
                        std::fprintf(stderr, "%s at %.8g in mode %d: expected %.8g, got %.8g\n",
                            name, sample.time, static_cast<int>(mode), expected, actual);
                        CHECK(false);
                    }
                }
            }
        };
#include "EasingSamples.inl"
    }

    void easing_function_tests(auto const& run)
    {
        namespace animation = media::Animation;
        using animation::EasingMode;
        using Limits = std::numeric_limits<double>;
        auto nan = Limits::quiet_NaN();
        auto infinity = Limits::infinity();
        struct Sample { double time, in, out, inOut; };

        auto verify_modes = [](auto const& easing)
        {
            CHECK(easing.EasingMode() == EasingMode::EaseOut);
            for (auto mode : { EasingMode::EaseInOut, EasingMode::EaseIn, EasingMode::EaseOut })
            {
                easing.EasingMode(mode);
                CHECK(easing.EasingMode() == mode);
            }
        };
        auto verify = [](char const* name, auto const& easing, std::initializer_list<Sample> samples)
        {
            for (auto [mode, expected_value] : { std::pair{ EasingMode::EaseIn, &Sample::in },
                std::pair{ EasingMode::EaseOut, &Sample::out }, std::pair{ EasingMode::EaseInOut, &Sample::inOut } })
            {
                easing.EasingMode(mode);
                for (auto const& sample : samples)
                {
                    auto expected = sample.*expected_value;
                    auto actual = easing.Ease(sample.time);
                    // Preserve the archived EasingFunctionTestBase comparison.
                    bool same = (std::isnan(expected) && std::isnan(actual)) ||
                        (std::isinf(expected) && std::isinf(actual)) ||
                        (std::abs(expected) - std::abs(actual) < 0.00001);
                    if (!same)
                    {
                        std::fprintf(stderr, "%s at %.17g in mode %d: expected %.17g, got %.17g\n",
                            name, sample.time, static_cast<int>(mode), expected, actual);
                        CHECK(false);
                    }
                }
            }
        };
#include "animation/EasingFunctionTests.inl"
    }

    void archived_xbf()
    {
        controls::Canvas canvas;
        ui::Application::LoadComponent(canvas, Windows::Foundation::Uri(L"ms-appx:///fixtures/SampleWithChecksum.xaml"),
            controls::Primitives::ComponentResourceLocation::Application);
        auto background = canvas.Background().as<media::SolidColorBrush>();
        CHECK(background.Color() == Windows::UI::Color{ 255, 0, 128, 0 });
    }

    void embedded_xbf()
    {
        namespace mrt = winrt::Microsoft::Windows::ApplicationModel::Resources;
        auto xaml = ui::Hosting::WindowsXamlManager::InitializeForCurrentThread();
        auto app = ui::Application::Current();
        CHECK(app);
        wchar_t pri[32768]{};
        auto length = GetFullPathNameW(L"fixtures\\EmbeddedComponents.pri", ARRAYSIZE(pri), pri, nullptr);
        CHECK(length && length < ARRAYSIZE(pri));
        mrt::ResourceManager resources(pri);
        auto request = app.ResourceManagerRequested(auto_revoke, [&](auto const&, auto const& args)
        {
            args.CustomResourceManager(resources);
        });

        auto map = resources.MainResourceMap();
        constexpr auto key = L"Files/fixtures/EmbeddedComponent.xbf";
        auto context = resources.CreateResourceContext();
        context.QualifierValues().Insert(L"Language", L"en-US");
        context.QualifierValues().Insert(L"Scale", L"100");
        auto english = map.TryGetValue(key, context);
        CHECK(english && english.Kind() == mrt::ResourceCandidateKind::EmbeddedData);
        context.QualifierValues().Insert(L"Language", L"fr-FR");
        context.QualifierValues().Insert(L"Scale", L"200");
        auto french = map.TryGetValue(key, context);
        CHECK(french && french.Kind() == mrt::ResourceCandidateKind::EmbeddedData);
        CHECK(!std::ranges::equal(english.ValueAsBytes(), french.ValueAsBytes()));

        // Both variants exist only in the PRI. LoadComponent must use the same
        // default qualifiers as the application's resource manager.
        auto selected = map.TryGetValue(key);
        CHECK(selected && selected.Kind() == mrt::ResourceCandidateKind::EmbeddedData);
        Windows::Foundation::Uri uri(L"ms-appx:///fixtures/EmbeddedComponent.xaml");
        if (std::ranges::equal(selected.ValueAsBytes(), english.ValueAsBytes()))
        {
            controls::Canvas canvas;
            ui::Application::LoadComponent(canvas, uri);
            CHECK(canvas.Background().as<media::SolidColorBrush>().Color() == Windows::UI::Color{ 255, 0, 128, 0 });
        }
        else
        {
            CHECK(std::ranges::equal(selected.ValueAsBytes(), french.ValueAsBytes()));
            controls::TextBlock block;
            ui::Application::LoadComponent(block, uri);
            CHECK(block.FontStyle() == Windows::UI::Text::FontStyle::Italic);
        }
    }

    void flyout_light_dismiss()
    {
        controls::Canvas canvas;
        controls::Button button;
        button.Width(80);
        button.Height(30);
        button.Content(box_value(L"Open"));
        controls::Canvas::SetLeft(button, 10);
        controls::Canvas::SetTop(button, 10);
        canvas.Children().Append(button);
        controls::Flyout flyout;
        flyout.Placement(controls::Primitives::FlyoutPlacementMode::Bottom);
        flyout.OverlayInputPassThroughElement(button);
        controls::Border popup;
        popup.Width(20);
        popup.Height(20);
        flyout.Content(popup);
        button.Flyout(flyout);

        int clicks{}, opened{}, closed{};
        button.Click([&](auto const&, auto const&) { ++clicks; });
        flyout.Opened([&](auto const&, auto const&) { ++opened; });
        flyout.Closed([&](auto const&, auto const&) { ++closed; });
        Host host({ 240, 200 });
        host.content(canvas);
        host.render();
        auto click = [&]
        {
            host.pointer(PointerAction::Down, 20, 20);
            host.pointer(PointerAction::Up, 20, 20);
        };
        click();
        CHECK(flyout.IsOpen() && clicks == 1 && opened == 1);
        click();
        CHECK(!flyout.IsOpen() && clicks == 2 && opened == 1 && closed == 1);
        click();
        CHECK(flyout.IsOpen() && clicks == 3 && opened == 2);
        button.ClickMode(controls::ClickMode::Press);
        click();
        CHECK(!flyout.IsOpen() && clicks == 4 && opened == 2 && closed == 2);
        click();
        CHECK(flyout.IsOpen() && clicks == 5 && opened == 3);
        flyout.Hide();

        ui::Input::KeyboardAccelerator accelerator;
        accelerator.Key(Key::K);
        accelerator.Modifiers(Modifiers::Control);
        int invoked{};
        accelerator.Invoked([&](auto const&, auto const& args) { ++invoked; args.Handled(true); });
        popup.KeyboardAccelerators().Append(accelerator);
        CHECK(accelerators::process(button, Key::K, Modifiers::Control).handled);
        CHECK(invoked == 1 && !flyout.IsOpen() && opened == 3);
    }

    void navigation_overflow()
    {
        controls::NavigationView nav;
        nav.Template(ui::Markup::XamlReader::Load(LR"(
            <ControlTemplate xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml" TargetType="NavigationView">
              <Grid x:Name="TopNavGrid">
                <Grid.ColumnDefinitions>
                  <ColumnDefinition Width="Auto"/><ColumnDefinition Width="Auto"/>
                </Grid.ColumnDefinitions>
                <ItemsRepeater x:Name="TopNavMenuItemsHost">
                  <ItemsRepeater.Layout><StackLayout Orientation="Horizontal"/></ItemsRepeater.Layout>
                </ItemsRepeater>
                <Button x:Name="TopNavOverflowButton" Grid.Column="1" Width="32" Height="30" Content="More"
                    Visibility="{Binding RelativeSource={RelativeSource TemplatedParent}, Path=TemplateSettings.OverflowButtonVisibility}">
                  <Button.Flyout>
                    <Flyout><ItemsRepeater x:Name="TopNavMenuItemsOverflowHost"/></Flyout>
                  </Button.Flyout>
                </Button>
              </Grid>
            </ControlTemplate>)").as<controls::ControlTemplate>());
        nav.PaneDisplayMode(controls::NavigationViewPaneDisplayMode::Top);
        controls::NavigationViewItem first, second, third;
        for (auto const& item : { first, second, third })
        {
            item.Width(60);
            item.Height(30);
            nav.MenuItems().Append(item);
        }
        Host host({ 210, 160 });
        host.content(nav);
        host.render();
        auto impl = get_self<controls::implementation::NavigationView>(nav);
        auto primary = impl->GetTemplateChild(L"TopNavMenuItemsHost").as<controls::ItemsRepeater>();
        auto overflow = impl->GetTemplateChild(L"TopNavMenuItemsOverflowHost").as<controls::ItemsRepeater>();
        auto button = impl->GetTemplateChild(L"TopNavOverflowButton").as<controls::Button>();
        CHECK(primary.ItemsSourceView().Count() == 3 && button.Visibility() == ui::Visibility::Collapsed);
        host.resize({ 130, 160 }, 1);
        host.render();
        CHECK(primary.ItemsSourceView().Count() == 1 && primary.ItemsSourceView().GetAt(0) == first);
        CHECK(overflow.ItemsSourceView().Count() == 2 && button.Visibility() == ui::Visibility::Visible);
        button.Flyout().ShowAt(button);
        host.render();
        CHECK(second.Focus(ui::FocusState::Keyboard));
        CHECK(host.key(Key::Enter, true) && nav.SelectedItem() == second && !button.Flyout().IsOpen());
        host.render();
        CHECK(primary.ItemsSourceView().GetAt(0) == second && primary.ItemsSourceView().Count() == 1);
        host.resize({ 210, 160 }, 1);
        host.render();
        CHECK(primary.ItemsSourceView().Count() == 3 && primary.ItemsSourceView().GetAt(0) == first);
        CHECK(primary.ItemsSourceView().GetAt(1) == second && second.IsSelected());
        CHECK(overflow.ItemsSourceView().Count() == 0 && button.Visibility() == ui::Visibility::Collapsed);
        auto data = single_threaded_observable_vector<Windows::Foundation::IInspectable>(
            { box_value(L"Home"), box_value(L"Settings") });
        nav.MenuItemsSource(data);
        host.render();
        auto model = data.GetAt(0);
        auto container = nav.ContainerFromMenuItem(model).as<controls::NavigationViewItem>();
        CHECK(unbox_value<hstring>(container.Content()) == L"Home" && nav.MenuItemFromContainer(container) == model);
        CHECK(primary.ItemsSourceView().Count() == 2);
        data.Append(box_value(L"About"));
        host.render();
        CHECK(primary.ItemsSourceView().Count() == 3);
        nav.MenuItemsSource(nullptr);
        host.render();
        nav.PaneDisplayMode(controls::NavigationViewPaneDisplayMode::Left);
        host.render();
        CHECK(nav.ContainerFromMenuItem(second) == second);
    }

    void tab_selection_with_tear_out()
    {
        controls::TabView tabs;
        tabs.CanTearOutTabs(true);
        controls::TabViewItem first, second, third;
        first.Header(box_value(L"Document 1"));
        second.Header(box_value(L"Document 2"));
        third.Header(box_value(L"Document 3"));
        for (auto const& tab : { first, second, third }) tabs.TabItems().Append(tab);

        Host host({ 640, 360 });
        host.content(tabs);
        host.render();
        CHECK(tabs.SelectedItem() == first && first.IsSelected() && !second.IsSelected() && !third.IsSelected());
        auto select = [&](controls::TabViewItem const& item)
        {
            auto peer = ui::Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(item);
            auto selection = peer.GetPattern(peers::PatternInterface::SelectionItem)
                .as<ui::Automation::Provider::ISelectionItemProvider>();
            selection.Select();
            CHECK(tabs.SelectedItem() == item && selection.IsSelected());
        };
        select(second);
        CHECK(!first.IsSelected() && !third.IsSelected());
        select(third);
        CHECK(!first.IsSelected() && !second.IsSelected());
        CHECK(tabs.TabItems().Size() == 3 && tabs.TabItems().GetAt(0) == first &&
            tabs.TabItems().GetAt(1) == second && tabs.TabItems().GetAt(2) == third);
    }

    struct Command : implements<Command, ui::Input::ICommand>
    {
        explicit Command(std::string& log) : log(log) {}
        bool CanExecute(Object const&) { return enabled; }
        void Execute(Object const& arg) { CHECK(unbox_value<int>(arg) == 42); log += 'E'; }
        event_token CanExecuteChanged(Handler const& value) { return changed.add(value); }
        void CanExecuteChanged(event_token const& token) noexcept { changed.remove(token); }
        void enable(bool value) { enabled = value; changed(nullptr, nullptr); }
        std::string& log;
        event<Handler> changed;
        bool enabled{ true };
    };

    void reentrant_route()
    {
        Host host({ 80, 40 });
        controls::Grid root;
        controls::Border oldParent, newParent;
        controls::Button child;
        root.Children().Append(oldParent);
        root.Children().Append(newParent);
        oldParent.Child(child);
        host.content(root);
        host.render();
        CHECK(child.Focus(ui::FocusState::Keyboard));
        std::string trace;
        oldParent.PreviewKeyDown([&](auto const&, auto const&) { trace += 'P'; });
        child.KeyDown([&](auto const&, auto const&)
        {
            trace += 'K';
            oldParent.Child(nullptr);
            newParent.Child(child);
        });
        oldParent.KeyDown([&](auto const&, auto const&) { trace += 'X'; });
        newParent.KeyDown([&](auto const&, auto const& args)
        {
            CHECK(args.OriginalSource() == child);
            trace += 'N';
        });
        root.KeyDown([&](auto const&, auto const&) { trace += 'R'; });
        host.key(Key::A, true);
        CHECK(trace == "PKNR");
    }

    void focus_selection_tests(auto const& run)
    {
        using Direction = ui::Input::FocusNavigationDirection;
        using Mode = ui::Input::XYFocusKeyboardNavigationMode;
        namespace Manager = winrt::Microsoft::UI::Xaml::Input;

        struct Scene
        {
            Host host{ { 120, 120 } };
            controls::Canvas canvas;
            controls::Button source;

            Scene()
            {
                place(source, 40, 40);
                host.content(canvas);
            }
            void place(controls::Button const& item, float x, float y)
            {
                item.Width(24);
                item.Height(24);
                controls::Canvas::SetLeft(item, x);
                controls::Canvas::SetTop(item, y);
                canvas.Children().Append(item);
            }
            void begin()
            {
                host.render();
                CHECK(source.Focus(ui::FocusState::Keyboard));
            }
        };
        struct Move { Key arrow, dpad, thumbstick; Direction direction; float x, y; };
        constexpr Move moves[]{
            { Key::Up, Key::GamepadDPadUp, Key::GamepadLeftThumbstickUp, Direction::Up, 40, 0 },
            { Key::Down, Key::GamepadDPadDown, Key::GamepadLeftThumbstickDown, Direction::Down, 40, 80 },
            { Key::Left, Key::GamepadDPadLeft, Key::GamepadLeftThumbstickLeft, Direction::Left, 0, 40 },
            { Key::Right, Key::GamepadDPadRight, Key::GamepadLeftThumbstickRight, Direction::Right, 80, 40 },
        };

        run(L"focus-selection-interaction", [&]
        {
            Scene scene;
            controls::Button candidate;
            candidate.AllowFocusOnInteraction(false);
            scene.place(candidate, 80, 40);
            scene.begin();
            auto click = [&]
            {
                scene.host.pointer(PointerAction::Down, 84, 44);
                scene.host.pointer(PointerAction::Up, 84, 44);
            };
            click();
            CHECK(scene.host.focused.get() == scene.source);
            CHECK(candidate.Focus(ui::FocusState::Keyboard));
            CHECK(scene.host.focused.get() == candidate);
            CHECK(scene.source.Focus(ui::FocusState::Keyboard));
            candidate.AllowFocusOnInteraction(true);
            click();
            CHECK(scene.host.focused.get() == candidate);
        });
        run(L"focus-selection-navigation-direction", [&]
        {
            for (auto const& move : moves)
            {
                Scene scene;
                controls::Button candidate;
                scene.place(candidate, move.x, move.y);
                scene.source.XYFocusKeyboardNavigation(Mode::Enabled);
                scene.begin();
                auto lastDirection = Direction::None;
                auto getting = candidate.GettingFocus(auto_revoke, [&](auto const&, auto const& args)
                {
                    lastDirection = args.Direction();
                });
                for (auto key : { move.arrow, move.dpad, move.thumbstick })
                {
                    CHECK(scene.source.Focus(ui::FocusState::Keyboard));
                    lastDirection = Direction::None;
                    CHECK(scene.host.key(key, true));
                    scene.host.key(key, false);
                    CHECK(scene.host.focused.get() == candidate && lastDirection == move.direction);
                }
            }
        });
        run(L"focus-selection-keyboard-arrows", [&]
        {
            auto xaml = ui::Hosting::WindowsXamlManager::InitializeForCurrentThread();
            Scene scene;
            scene.begin();
            for (auto const& move : moves)
                for (auto key : { move.arrow, move.dpad, move.thumbstick })
                {
                    scene.host.key(key, true);
                    auto device = key == move.arrow ? Manager::LastInputDeviceType::Keyboard :
                        Manager::LastInputDeviceType::GamepadOrRemote;
                    CHECK(Manager::InputManager::GetLastInputDeviceType() == device);
                    scene.host.key(key, false);
                }
        });
        run(L"focus-selection-directional-candidate", [&]
        {
            Scene scene;
            controls::Button candidate;
            scene.place(candidate, 80, 40);
            scene.source.XYFocusKeyboardNavigation(Mode::Enabled);
            candidate.XYFocusKeyboardNavigation(Mode::Disabled);
            scene.begin();
            CHECK(scene.host.key(Key::Right, true));
            CHECK(scene.host.focused.get() == candidate);
        });
        run(L"focus-selection-no-candidate", [&]
        {
            Scene scene;
            scene.source.XYFocusKeyboardNavigation(Mode::Enabled);
            scene.begin();
            CHECK(!scene.host.key(Key::Right, true));
            CHECK(scene.host.focused.get() == scene.source);
        });
        run(L"focus-selection-inherited-mode", [&]
        {
            Scene scene;
            controls::Button candidate;
            scene.place(candidate, 80, 40);
            CHECK(scene.source.XYFocusKeyboardNavigation() == Mode::Auto);
            scene.begin();
            CHECK(!scene.host.key(Key::Right, true));
            CHECK(scene.host.focused.get() == scene.source);
        });
        run(L"focus-selection-disabled-mode", [&]
        {
            Scene scene;
            controls::Button candidate;
            scene.place(candidate, 80, 40);
            scene.canvas.XYFocusKeyboardNavigation(Mode::Enabled);
            scene.source.XYFocusKeyboardNavigation(Mode::Disabled);
            scene.begin();
            CHECK(!scene.host.key(Key::Right, true));
            CHECK(scene.host.focused.get() == scene.source);
        });
        run(L"focus-selection-non-visual", [&]
        {
            Scene scene;
            scene.begin();
            media::SolidColorBrush brush;
            auto result = Manager::FocusManager::TryFocusAsync(brush, ui::FocusState::Keyboard).GetResults();
            CHECK(result && !result.Succeeded() && scene.host.focused.get() == scene.source);
        });
    }

    void tab_navigation()
    {
        Host host({ 100, 100 });
        controls::Grid grid;
        controls::Button first, skipped, second, last;
        last.TabIndex(2);
        first.TabIndex(1);
        second.TabIndex(1);
        skipped.IsEnabled(false);
        grid.Children().Append(last);
        grid.Children().Append(first);
        grid.Children().Append(skipped);
        grid.Children().Append(second);
        grid.TabFocusNavigation(ui::Input::KeyboardNavigationMode::Cycle);
        host.content(grid);
        host.render();
        CHECK(host.navigate(false, true) && host.focused.get() == first);
        using Manager = ui::Input::FocusManager;
        ui::Input::FindNextElementOptions options;
        options.SearchRoot(grid);
        CHECK(Manager::GetFocusedElement(host.root) == first);
        CHECK(Manager::FindFirstFocusableElement(grid) == first && Manager::FindLastFocusableElement(grid) == last);
        CHECK(Manager::FindNextElement(ui::Input::FocusNavigationDirection::Next, options) == second);
        guid transaction{};
        auto losing = first.LosingFocus([&](auto const&, auto const& args)
        {
            CHECK(args.OldFocusedElement() == first && args.NewFocusedElement() == second);
            transaction = args.CorrelationId();
        });
        auto getting = second.GettingFocus([&](auto const&, auto const& args)
        {
            CHECK(args.CorrelationId() == transaction && args.TryCancel());
        });
        CHECK(!Manager::TryMoveFocus(ui::Input::FocusNavigationDirection::Next, options));
        CHECK(host.focused.get() == first && transaction != guid{});
        first.LosingFocus(losing);
        second.GettingFocus(getting);
        auto token = first.KeyDown([](auto const&, auto const& args) { args.Handled(true); });
        CHECK(host.key(Key::Tab, true) && host.focused.get() == first);
        first.KeyDown(token);
        CHECK(host.key(Key::Tab, true) && host.focused.get() == second);
        CHECK(host.key(Key::Tab, true) && host.focused.get() == last);
        CHECK(host.key(Key::Tab, true) && host.focused.get() == first);
        CHECK(host.navigate(true) && host.focused.get() == last);
        grid.TabFocusNavigation(ui::Input::KeyboardNavigationMode::Local);
        CHECK(!host.navigate(false) && host.focused.get() == last);
    }

    void attached_interactions()
    {
        namespace interactions = winrt::Microsoft::UI::Private::Controls;
        Host host({ 120, 60 });
        controls::Button button;
        host.content(button);
        host.render();
        CHECK(button.Focus(ui::FocusState::Keyboard));
        interactions::SliderInteraction slider;
        CHECK(slider.try_as<ui::DependencyObject>());
        int normal{};
        button.KeyDown([&](auto&&, auto&&) { ++normal; });
        button.Interactions().Append(slider.as<ui::InteractionBase>());
        host.key(Key::Right, true);
        CHECK(slider.Position() == 1 && normal == 0);
        button.Interactions().Clear();
        host.key(Key::Right, true);
        CHECK(slider.Position() == 1 && normal == 1);
        interactions::ButtonInteraction action;
        CHECK(action.try_as<ui::DependencyObject>());
        int invoked{};
        action.Invoked([&](auto&&, auto const& args)
        {
            CHECK(args.Target() == button);
            ++invoked;
        });
        button.Interactions().Append(action.as<ui::InteractionBase>());
        host.key(Key::Space, true);
        CHECK(action.IsPressing() && !button.IsPressed() && !invoked);
        host.key(Key::Space, false);
        CHECK(!action.IsPressing() && invoked == 1);
    }

    void interaction()
    {
        std::string events;
        auto cmd = make_self<Command>(events);
        controls::Button button;
        button.CommandParameter(box_value(42));
        button.Command(cmd.as<ui::Input::ICommand>());
        button.Content(box_value(L"Inspect"));
        controls::ControlTemplate blueprint;
        int builds{};
        get_self<controls::implementation::ControlTemplate>(blueprint)->build = [&](auto const& owner)
        {
            ++builds;
            controls::Border child;
            child.Name(L"part");
            get_self<controls::implementation::Control>(owner)->template_binding(child,
                controls::Border::BackgroundProperty(), controls::Control::BackgroundProperty());
            return child;
        };
        button.Template(blueprint);
        CHECK(button.ApplyTemplate() && !button.ApplyTemplate() && builds == 1);
        auto part = button.as<controls::IControlProtected>().GetTemplateChild(L"part").as<controls::Border>();
        CHECK(part && part.FindName(L"part") == part && !button.FindName(L"part"));
        auto brush = media::SolidColorBrush({ 255, 23, 44, 65 });
        button.Background(brush);
        CHECK(part.Background() == brush);
        part.Background(nullptr);
        CHECK(!part.Background());
        part.ClearValue(controls::Border::BackgroundProperty());
        CHECK(part.Background() == brush);
        CHECK(part == button.ContentTemplateRoot());
        button.Template(nullptr);
        CHECK(!button.as<controls::IControlProtected>().GetTemplateChild(L"part") && !part.Parent());
        button.Background(nullptr);
        CHECK(part.Background() == brush);

        controls::Grid grid;
        grid.Children().Append(button);
        Host host({ 120, 60 });
        host.content(grid);
        host.render();
        button.Click([&](auto const&, auto const& args)
        {
            CHECK(args.OriginalSource() == button);
            events += 'C';
        });
        grid.PreviewKeyDown([&](auto const&, auto const& args)
        {
            CHECK(args.OriginalSource() == button);
            events += 'P';
        });
        grid.KeyDown([&](auto const&, auto const&) { events += 'B'; });
        button.KeyDown([&](auto const&, auto const&) { events += 'K'; });
        CHECK(button.Focus(ui::FocusState::Keyboard));
        host.key(Key::A, true);
        CHECK(events == "PKB");
        events.clear();
        auto characters = button.CharacterReceived([&](auto const&, auto const& args)
        {
            CHECK(args.OriginalSource() == button && args.KeyStatus().RepeatCount == 1);
            events += 'T';
            if (args.Character() == u'B') args.Handled(true);
        });
        auto bubble = grid.CharacterReceived([&](auto const&, auto const& args)
        {
            CHECK(args.Character() == u'A');
            events += 'B';
        });
        CHECK(!host.character(u'A', { 1 }) && host.character(u'B', { 1 }));
        CHECK(events == "TBT");
        grid.CharacterReceived(bubble);
        button.CharacterReceived(characters);
        events.clear();
        auto down = ui::UIElement::KeyDownEvent();
        CHECK(down == ui::UIElement::KeyDownEvent() && down != ui::UIElement::PreviewKeyDownEvent());
        CHECK(ui::UIElement::PointerWheelChangedEvent() != ui::UIElement::DoubleTappedEvent());
        CHECK(ui::UIElement::GettingFocusEvent() && ui::UIElement::ContextRequestedEvent());
        int handled{};
        ui::Input::KeyEventHandler observer = [&](auto const& sender, auto const& args)
        {
            CHECK(sender == grid && args.OriginalSource() == button && args.Handled());
            ++handled;
        };
        Object handler{ nullptr };
        copy_from_abi(handler, get_abi(observer));
        grid.AddHandler(down, handler, true);
        host.key(Key::Space, true);
        CHECK(button.IsPressed() && events == "P" && handled == 1);
        grid.RemoveHandler(down, handler);
        host.key(Key::Space, false);
        CHECK(!button.IsPressed() && events == "PCE");
        events.clear();
        host.key(Key::A, true);
        CHECK(events == "PKB" && handled == 1);
        events.clear();
        int taps{}, lost{};
        auto tapped = grid.Tapped([&](auto const&, auto const& args)
        {
            auto point = args.GetPosition(button);
            CHECK(args.OriginalSource() == button && point.X == 20 && point.Y == 10);
            ++taps;
        });
        button.PointerCaptureLost([&](auto const&, auto const& args)
        {
            CHECK(args.Pointer().PointerId() == 1);
            ++lost;
        });
        host.message(WM_LBUTTONDOWN, 0, MAKELPARAM(20, 10));
        CHECK(button.PointerCaptures().Size() == 1 && button.PointerCaptures().GetAt(0).IsInContact());
        CHECK(button.IsPointerOver() && button.IsPressed());
        host.message(WM_LBUTTONUP, 0, MAKELPARAM(20, 10));
        CHECK(!button.IsPressed() && events == "CE" && taps == 1 && lost == 1);
        grid.Tapped(tapped);
        cmd->enable(false);
        CHECK(!button.IsEnabled());
        host.pointer(PointerAction::Down, 10, 10);
        host.pointer(PointerAction::Up, 10, 10);
        CHECK(events == "CE");
        cmd->enable(true);
        auto peer = peers::FrameworkElementAutomationPeer::CreatePeerForElement(button);
        CHECK(peer && peer == peers::FrameworkElementAutomationPeer::FromElement(button));
        CHECK(peer.GetName() == L"Inspect" && peer.GetClassName() == L"Button" && peer.IsEnabled());
        auto provider = peer.GetPattern(peers::PatternInterface::Invoke).as<ui::Automation::Provider::IInvokeProvider>();
        provider.Invoke();
        CHECK(events == "CECE");
        controls::Flyout flyout;
        button.Flyout(flyout);
        provider.Invoke();
        CHECK(flyout.IsOpen() && flyout.XamlRoot() == host.root && flyout.Target() == button);
        controls::Border popup;
        popup.Width(12);
        popup.Height(8);
        flyout.Content(popup);
        host.render();
        CHECK(popup.XamlRoot() == host.root && popup.ActualWidth() == 12);
        bool cancel = true;
        auto closing = flyout.Closing([&](auto const&, auto const& args) { args.Cancel(std::exchange(cancel, false)); });
        flyout.Hide();
        CHECK(flyout.IsOpen());
        CHECK(host.key(Key::Escape, true));
        CHECK(!flyout.IsOpen() && !popup.XamlRoot() && !flyout.Target());
        flyout.Closing(closing);
        using Base = controls::Primitives::FlyoutBase;
        Base::SetAttachedFlyout(button, flyout);
        Base::ShowAttachedFlyout(button);
        CHECK(flyout.IsOpen());
        flyout.Hide();
        Base::SetAttachedFlyout(button, nullptr);

        controls::PickerFlyout picker;
        picker.ConfirmationButtonsVisible(true);
        picker.Content(popup);
        auto result = picker.ShowAtAsync(button);
        std::string order;
        auto confirmed = picker.Confirmed([&](auto const&, auto const&)
        {
            CHECK(result.Status() == winrt::Windows::Foundation::AsyncStatus::Completed);
            order += 'C';
        });
        auto closed = picker.Closed([&](auto const&, auto const&) { order += 'X'; });
        picker.as<controls::Primitives::IPickerFlyoutBaseOverrides>().OnConfirmed();
        CHECK(result.GetResults() && order == "CX");
        auto canceled = picker.ShowAtAsync(button);
        picker.Hide();
        CHECK(!canceled.GetResults() && order == "CXX");
        picker.Confirmed(confirmed);
        picker.Closed(closed);
        host.pointer(PointerAction::Down, 10, 10);
        grid.Children().Clear();
        CHECK(!button.IsPressed() && button.PointerCaptures().Size() == 0 && !host.focused.get());
        auto weak = make_weak(button);
        button = nullptr;
        CHECK(!weak.get() && !peer.IsEnabled());
        cmd->enable(false);
    }

    void pointer_history()
    {
        using Action = PointerAction;
        using Device = input::PointerDeviceType;
        Host host({ 100, 100 });
        controls::Border panel;
        panel.Margin({ 10, 7, 0, 0 });
        host.content(panel);
        host.render();
        std::vector<uint32_t> lost;
        ui::Input::PointerRoutedEventArgs saved{ nullptr };
        int wheel{}, taps{}, cancels{};
        panel.PointerPressed([&](auto const&, auto const& args)
        {
            CHECK(args.Pointer().IsInContact() && args.Pointer().PointerDeviceType() == Device::Touch);
            CHECK(panel.CapturePointer(args.Pointer()));
            args.Handled(true);
        });
        panel.PointerMoved([&](auto const&, auto const& args) { saved = args; });
        panel.PointerCaptureLost([&](auto const&, auto const& args) { lost.push_back(args.Pointer().PointerId()); });
        panel.PointerCanceled([&](auto const&, auto const&) { ++cancels; });
        panel.Tapped([&](auto const&, auto const& args)
        {
            CHECK(args.PointerDeviceType() == Device::Touch && args.GetPosition(panel).X == 10);
            ++taps;
        });
        panel.PointerWheelChanged([&](auto const&, auto const& args)
        {
            auto point = args.GetCurrentPoint(panel);
            CHECK(point.Position().X == 20 && point.Position().Y == 13);
            CHECK(point.PointerDeviceType() == Device::Mouse);
            wheel += point.Properties().MouseWheelDelta();
        });
        auto contact = [](uint32_t id, float x, Action action)
        {
            return pointer_point(id, Device::Touch, { x, 20 }, action == Action::Down || action == Action::Move, action);
        };
        CHECK(host.pointer(Action::Down, { contact(7, 20, Action::Down) }));
        CHECK(host.pointer(Action::Down, { contact(8, 21, Action::Down) }));
        CHECK(panel.PointerCaptures().Size() == 2);
        auto first = contact(7, 20, Action::Move);
        auto last = contact(7, 21, Action::Move);
        host.pointer(Action::Move, { last, first }, Modifiers::Shift);
        host.pointer(Action::Up, { contact(7, 20, Action::Up) });
        CHECK(taps == 1 && lost == std::vector<uint32_t>{ 7 });
        CHECK(panel.PointerCaptures().Size() == 1 && panel.PointerCaptures().GetAt(0).PointerId() == 8);
        host.pointer(Action::Cancel, { contact(8, 21, Action::Cancel) });
        CHECK(panel.PointerCaptures().Size() == 0 && cancels == 1 && taps == 1);
        CHECK(lost == std::vector<uint32_t>({ 7, 8 }) && host.pointers.empty());
        CHECK(saved && saved.KeyModifiers() == Modifiers::Shift && saved.Pointer().IsInContact());
        auto history = saved.GetIntermediatePoints(panel);
        CHECK(history.Size() == 2 && history.GetAt(0).Position().X == 11 && history.GetAt(1).Position().X == 10);
        CHECK(history.GetAt(1).FrameId() == first.FrameId() && saved.GetCurrentPoint(nullptr) == last);
        host.message(WM_MOUSEWHEEL, MAKEWPARAM(0, 120), MAKELPARAM(30, 20));
        CHECK(wheel == 120);
    }

    void accessibility()
    {
        using AP = ui::Automation::AutomationProperties;
        using FE = peers::FrameworkElementAutomationPeer;
        using Direction = peers::AutomationNavigationDirection;
        controls::NavigationView view;
        controls::NavigationViewItem group, leaf;
        group.MenuItems().Append(controls::NavigationViewItem{});
        view.MenuItems().Append(group);
        view.MenuItems().Append(leaf);
        Host host({ 220, 160 });
        host.content(view);
        host.render();
        CHECK(view.DisplayMode() == controls::NavigationViewDisplayMode::Minimal && !view.IsPaneOpen());
        CHECK(FE::CreatePeerForElement(group).IsOffscreen());
        view.PaneDisplayMode(controls::NavigationViewPaneDisplayMode::Left);
        host.render();
        AP::SetName(group, L"Group");
        AP::SetAutomationId(group, L"group-id");
        AP::SetHelpText(group, L"Expand to show items");
        AP::SetLabeledBy(leaf, group);
        AP::SetPositionInSet(group, 1);
        AP::SetSizeOfSet(group, 2);
        auto related = AP::GetControlledPeers(group);
        related.Append(leaf);
        CHECK(related == AP::GetControlledPeers(group) && !AP::GetControlledPeers(leaf).Size());
        CHECK(group.ReadLocalValue(AP::ControlledPeersProperty()) == ui::DependencyProperty::UnsetValue());
        AP::GetAnnotations(group).Append(ui::Automation::AutomationAnnotation(ui::Automation::AnnotationType::Comment, leaf));

        auto root = FE::CreatePeerForElement(view);
        auto first = FE::CreatePeerForElement(group);
        auto last = FE::CreatePeerForElement(leaf);
        CHECK(root.GetChildren().Size() == 2);
        CHECK(root.Navigate(Direction::FirstChild) == first && root.Navigate(Direction::LastChild) == last);
        CHECK(first.GetParent() == root && last.Navigate(Direction::Parent) == root);
        CHECK(first.Navigate(Direction::NextSibling) == last && last.Navigate(Direction::PreviousSibling) == first);
        CHECK(!last.Navigate(Direction::NextSibling));
        CHECK(first.GetName() == L"Group" && first.GetAutomationId() == L"group-id");
        CHECK(first.GetHelpText() == L"Expand to show items" && first.GetPositionInSet() == 1 && first.GetSizeOfSet() == 2);
        CHECK(first.GetControlledPeers().GetAt(0) == last && first.GetAnnotations().GetAt(0).Peer() == last);
        CHECK(last.GetLabeledBy() == first && last.GetName() == first.GetName());
        CHECK(first.IsControlElement() && first.IsContentElement() && !first.IsOffscreen());
        auto point = first.GetClickablePoint();
        CHECK(root.GetElementFromPoint(point) == first);
        first.SetFocus();
        CHECK(root.GetFocusedElement() == first && first.HasKeyboardFocus());
        auto expand = first.GetPattern(peers::PatternInterface::ExpandCollapse).as<ui::Automation::Provider::IExpandCollapseProvider>();
        expand.Expand();
        CHECK(group.IsExpanded());
        expand.Collapse();
        CHECK(!group.IsExpanded() && !last.GetPattern(peers::PatternInterface::ExpandCollapse));
        auto selection = root.GetPattern(peers::PatternInterface::Selection).as<ui::Automation::Provider::ISelectionProvider>();
        auto select = first.GetPattern(peers::PatternInterface::SelectionItem).as<ui::Automation::Provider::ISelectionItemProvider>();
        CHECK(!first.GetPattern(peers::PatternInterface::Invoke));
        int calls{};
        auto invoked = view.ItemInvoked([&](auto const&, auto const& args)
        {
            CHECK(args.InvokedItemContainer() == group);
            ++calls;
        });
        group.SelectsOnInvoked(false);
        select.Select();
        CHECK(calls == 1 && !select.IsSelected() && selection.GetSelection().empty());
        group.SelectsOnInvoked(true);
        select.AddToSelection();
        select.Select();
        CHECK(calls == 3);
        view.ItemInvoked(invoked);
        CHECK(select.IsSelected() && selection.GetSelection().size() == 1 && !selection.CanSelectMultiple());
        select.RemoveFromSelection();
        CHECK(!select.IsSelected() && selection.GetSelection().empty());
        view.MenuItems().RemoveAt(0);
        CHECK(!first.GetParent() && first.IsOffscreen() && root.GetChildren().Size() == 1);
        auto impl = get_self<peers::implementation::AutomationPeer>(first);
        auto raw = impl->ProviderFromPeer(last);
        CHECK(impl->ProviderFromPeer(last) == raw && impl->PeerFromProvider(raw) == last);
        AP::GetControlledPeers(group).Clear();
        AP::GetAnnotations(group).Clear();
        AP::SetLabeledBy(leaf, nullptr);

        controls::Primitives::ToggleButton toggle;
        auto provider = FE::CreatePeerForElement(toggle).GetPattern(peers::PatternInterface::Toggle)
            .as<ui::Automation::Provider::IToggleProvider>();
        CHECK(provider.ToggleState() == ui::Automation::ToggleState::Off);
        provider.Toggle();
        CHECK(provider.ToggleState() == ui::Automation::ToggleState::On && toggle.IsChecked().Value());
    }

    void implicit_style()
    {
        auto width = ui::FrameworkElement::WidthProperty();
        auto styleDP = ui::FrameworkElement::StyleProperty();
        controls::Button button;
        controls::Grid root;
        root.Children().Append(button);
        auto name = get_class_name(button);
        TypeName type{ name, winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata };
        auto makeStyle = [&](double value)
        {
            ui::Style result(type);
            result.Setters().Append(ui::Setter(width, box_value(value)));
            return result;
        };
        auto dict = root.Resources();
        dict.Insert(box_value(name), box_value(19.));
        dict.Insert(box_value(type), makeStyle(24));
        Host host({ 120, 40 });
        host.content(root);
        host.render();
        CHECK(button.Width() == 24 && !button.Style());
        CHECK(button.ReadLocalValue(styleDP) == ui::DependencyProperty::UnsetValue());
        CHECK(unbox_value<double>(dict.Lookup(box_value(name))) == 19);
        CHECK(dict.Size() == 2 && dict.HasKey(box_value(type)));
        button.Resources().Insert(box_value(type), makeStyle(37));
        CHECK(button.Width() == 37);
        button.Style(makeStyle(42));
        CHECK(button.Width() == 42);
        button.ClearValue(styleDP);
        CHECK(button.Width() == 37);
        button.Style(nullptr);
        CHECK(std::isnan(button.Width()) && !button.ReadLocalValue(styleDP));
        button.ClearValue(styleDP);
        CHECK(button.Width() == 37);
        button.Resources().Remove(box_value(type));
        CHECK(button.Width() == 24);
        dict.Remove(box_value(type));
        CHECK(std::isnan(button.Width()) && dict.Size() == 1);
    }

    void scrolling()
    {
        Host host({ 80, 40 });
        controls::ScrollViewer view;
        view.VerticalScrollBarVisibility(controls::ScrollBarVisibility::Auto);
        controls::Border child;
        child.Height(120);
        view.Content(child);
        host.content(view);
        host.render();
        CHECK(view.ViewportHeight() == 40 && view.ScrollableHeight() == 80);
        int changes{};
        view.ViewChanged([&](auto const&, auto const& args) { CHECK(!args.IsIntermediate()); ++changes; });
        CHECK(view.ChangeView(nullptr, 30., nullptr, true));
        host.render();
        CHECK(changes == 1 && child.ActualOffset().y == -30);
        view.RegisterAnchorCandidate(child);
        CHECK(view.CurrentAnchor() == child);
        view.UnregisterAnchorCandidate(child);
        CHECK(!view.CurrentAnchor());
        view.ScrollToVerticalOffset(300);
        CHECK(view.VerticalOffset() == 80 && changes == 2);
        child.Height(25);
        host.render();
        CHECK(!view.VerticalOffset() && !view.ScrollableHeight() && changes == 3);
        view.ZoomToFactor(2);
        host.render();
        CHECK(view.ZoomFactor() == 2 && view.ScrollableHeight() == 10);
        CHECK(child.TransformToVisual(view).TransformPoint({ 1, 3 }).Y == 6);

        ui::Shapes::Rectangle shape;
        media::RectangleGeometry clip;
        clip.Rect({ 0, 0, 20, 20 });
        shape.Clip(clip);
        shape.Fill(media::SolidColorBrush({ 255, 0, 255, 0 }));
        host.content(shape);
        host.render();
        CHECK(host.frame.pixels[0] == 0xff00ff00 && !host.frame.pixels[24]);
        CHECK(!ui::implementation::UIElement::node(shape).hit(24, 8));
    }

    void icon_sources()
    {
        controls::FontIconSource source;
        source.Glyph(L"A");
        auto first = source.CreateIconElement().as<controls::FontIcon>();
        weak_ref<controls::IconElement> released;
        {
            auto second = source.CreateIconElement().as<controls::FontIcon>();
            CHECK(first != second && first.Glyph() == L"A" && second.Glyph() == L"A");
            released = second;
        }
        CHECK(!released.get());
        source.Glyph(L"B");
        CHECK(first.Glyph() == L"B");
        controls::AnimatedIcon owner;
        owner.FallbackIconSource(source);
        CHECK(owner.FallbackIconSource() == source);
        owner.FallbackIconSource(nullptr);
    }

    void presenter()
    {
        controls::ContentPresenter presenter;
        controls::Border content;
        content.Width(30);
        content.Height(16);
        presenter.Padding({ 11, 5, 11, 6 });
        presenter.BorderThickness({ 1, 1, 1, 1 });
        presenter.Content(content);
        presenter.Measure({ 140, 50 });
        CHECK(presenter.DesiredSize().Width == 54 && presenter.DesiredSize().Height == 29);
        controls::AnimatedIcon::SetState(presenter, L"Normal");
        CHECK(controls::AnimatedIcon::GetState(presenter) == L"Normal");
        Host host({ 140, 50 });
        host.content(presenter);
        host.render();
        CHECK(content.Parent() == presenter && content.ActualWidth() == 30);
        presenter.Content(nullptr);
        CHECK(!content.XamlRoot());
        presenter.Measure({ 140, 50 });
        CHECK(presenter.DesiredSize().Width == 24 && presenter.DesiredSize().Height == 13);
    }

    void phone_contracts()
    {
        namespace animation = media::Animation;
        using Info = animation::CommonNavigationTransitionInfo;
        Info common;
        auto state = common.as<animation::INavigationTransitionInfoOverrides>();
        CHECK(state.GetNavigationStateCore() == L"0");
        state.SetNavigationStateCore(L"1");
        CHECK(common.IsStaggeringEnabled() && state.GetNavigationStateCore() == L"1");
        state.SetNavigationStateCore(L"0");
        CHECK(!common.IsStaggeringEnabled());

        controls::Border target;
        Info::SetIsStaggerElement(target, true);
        CHECK(Info::GetIsStaggerElement(target));
        target.ClearValue(Info::IsStaggerElementProperty());
        CHECK(!Info::GetIsStaggerElement(target));
        animation::NavigationThemeTransition theme;
        animation::SlideNavigationTransitionInfo slide;
        slide.Effect(animation::SlideNavigationTransitionEffect::FromRight);
        theme.DefaultNavigationTransitionInfo(slide);
        CHECK(theme.DefaultNavigationTransitionInfo() == slide);
        CHECK(slide.Effect() == animation::SlideNavigationTransitionEffect::FromRight);

        controls::ItemsPickedEventArgs items;
        auto added = items.AddedItems();
        added.Append(target);
        CHECK(items.AddedItems() == added && items.AddedItems().GetAt(0) == target);
        CHECK(items.RemovedItems().Size() == 0);
        controls::DatePickedEventArgs date;
        controls::TimePickedEventArgs time;
        CHECK(date.OldDate() == date.NewDate() && time.OldTime() == time.NewTime());
    }

    void navigation_controls()
    {
        controls::NavigationView nav;
        controls::NavigationViewItem a, b;
        a.Content(box_value(L"A"));
        b.Content(box_value(L"B"));
        nav.MenuItems().Append(a);
        nav.MenuItems().Append(b);
        std::string log;
        nav.ItemInvoked([&](auto const&, auto const& args)
        {
            auto item = args.InvokedItemContainer();
            CHECK((item == a || item == b) && args.InvokedItem() == item.template as<controls::NavigationViewItem>().Content());
            log += 'I';
        });
        nav.SelectionChanged([&](auto const&, auto const& args)
        {
            CHECK(args.SelectedItem() == nav.SelectedItem());
            log += 'S';
        });
        using Pane = controls::NavigationViewPaneDisplayMode;
        using Mode = controls::NavigationViewDisplayMode;
        std::string modes;
        nav.DisplayModeChanged([&](auto const&, auto const& args)
        {
            CHECK(nav.DisplayMode() == args.DisplayMode());
            modes += char('0' + int(args.DisplayMode()));
        });
        Host host({ 120, 90 });
        nav.PaneDisplayMode(Pane::Left);
        host.content(nav);
        host.render();
        CHECK(nav.DisplayMode() == Mode::Expanded && nav.IsPaneOpen() && a.ActualHeight() == 40);
        nav.PaneDisplayMode(Pane::LeftCompact);
        host.render();
        CHECK(!nav.IsPaneOpen() && a.ActualWidth() == 48);
        nav.PaneDisplayMode(Pane::LeftMinimal);
        host.render();
        nav.PaneDisplayMode(Pane::Auto);
        host.render();
        CHECK(modes == "2100" && !nav.IsPaneOpen() && !a.ActualWidth());
        for (auto width : { 641.f, 1008.f, 640.f, 641.f })
        {
            host.resize({ width, 90 }, 1);
            host.render();
            CHECK(nav.IsPaneOpen() == (width == 1008));
        }
        CHECK(modes == "21001201" && a.ActualWidth() == 48);
        CHECK(nav.Focus(ui::FocusState::Keyboard));
        host.key(Key::Enter, true);
        CHECK(log == "IS" && nav.SelectedItem() == a && a.IsSelected());
        host.key(Key::Enter, true);
        CHECK(log == "ISI");
        host.key(Key::Down, true);
        CHECK(log == "ISI" && b.FocusState() == ui::FocusState::Keyboard && nav.SelectedItem() == a);
        host.key(Key::Space, true);
        CHECK(log == "ISIIS" && nav.SelectedItem() == b && !a.IsSelected() && b.IsSelected());
        nav.SelectionFollowsFocus(controls::NavigationViewSelectionFollowsFocus::Enabled);
        host.key(Key::Home, true);
        CHECK(log == "ISIISIS" && nav.SelectedItem() == a && a.IsSelected() && !b.IsSelected());
        host.key(Key::End, true);
        CHECK(log == "ISIISISIS" && nav.SelectedItem() == b);
        host.pointer(PointerAction::Down, 10, 10);
        host.pointer(PointerAction::Up, 10, 10);
        CHECK(log == "ISIISISISIS" && nav.SelectedItem() == a && !nav.IsPaneOpen());
        auto peer = peers::FrameworkElementAutomationPeer::CreatePeerForElement(nav);
        CHECK(peer && peer.GetClassName() == L"NavigationView");
        controls::Primitives::ToggleButton toggle;
        host.content(toggle);
        int checked{};
        toggle.Checked([&](auto const&, auto const&) { ++checked; });
        toggle.Focus(ui::FocusState::Keyboard);
        std::string trace;
        toggle.RegisterPropertyChangedCallback(controls::Primitives::ButtonBase::IsPressedProperty(),
            [&](auto const&, auto const&) { trace += toggle.IsPressed() ? '+' : '-'; });
        toggle.Click([&](auto const&, auto const&) { CHECK(toggle.IsPressed()); trace += 'C'; });
        host.key(Key::Enter, true);
        host.key(Key::Enter, true);
        CHECK(checked == 0 && trace == "+");
        host.key(Key::Enter, false);
        CHECK(checked == 1 && toggle.IsChecked().Value() && trace == "+C-");
        host.key(Key::Enter, true);
        host.key(Key::Enter, false);
        CHECK(checked == 1 && !toggle.IsChecked().Value() && trace == "+C-+C-");
        host.key(Key::Space, true);
        host.focus(nullptr, ui::FocusState::Unfocused);
        host.key(Key::Space, false);
        CHECK(!toggle.IsPressed() && trace == "+C-+C-+-");
    }

    void automation_client()
    {
        WNDCLASSW wc{};
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpfnWndProc = DefWindowProcW;
        wc.lpszClassName = L"WinUI.AutomationTest";
        CHECK(RegisterClassW(&wc));
        auto hwnd = CreateWindowExW(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, wc.lpszClassName, L"WinUI",
            WS_POPUP, 40, 40, 160, 90, nullptr, nullptr, wc.hInstance, nullptr);
        CHECK(hwnd);
        Host host({ 160, 90 }, hwnd);
        controls::Grid grid;
        controls::Button button;
        controls::Primitives::ToggleButton toggle;
        ui::Automation::AutomationProperties::SetAutomationId(button, L"inspect");
        ui::Automation::AutomationProperties::SetAutomationId(toggle, L"switch");
        button.Content(box_value(L"Inspect"));
        button.Height(40);
        button.VerticalAlignment(ui::VerticalAlignment::Top);
        toggle.Height(40);
        toggle.VerticalAlignment(ui::VerticalAlignment::Bottom);
        int invoked{};
        DWORD callbackThread{};
        button.Click([&](auto const&, auto const&) { ++invoked; callbackThread = GetCurrentThreadId(); });
        grid.Children().Append(button);
        grid.Children().Append(toggle);
        host.content(grid);
        ShowWindow(hwnd, SW_SHOWNOACTIVATE);
        host.render();
        test::automation::inspect_process(hwnd);
        CHECK(invoked == 1 && callbackThread == GetCurrentThreadId() && toggle.IsChecked().Value());
        host.close();
        CHECK(DestroyWindow(hwnd));
        CHECK(UnregisterClassW(wc.lpszClassName, wc.hInstance));
    }

    void window_messages()
    {
        // Dispatch through an HWND with no dependency on a desktop session's focus.
        auto hwnd = CreateWindowExW(0, L"STATIC", L"WinUI test", WS_POPUP, 0, 0, 80, 48,
            nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        CHECK(hwnd);
        Host host({ 80, 48 }, hwnd);
        controls::Button action;
        int clicks{};
        action.Click([&](auto const&, auto const&) { ++clicks; });
        host.content(action);
        CHECK(host.message(WM_SIZE, 0, MAKELPARAM(100, 55)));
        CHECK(host.message(WM_PAINT, 0, 0));
        CHECK(action.ActualWidth() == 100 && host.frame.height == 55);
        host.message(WM_LBUTTONDOWN, 0, MAKELPARAM(12, 6));
        host.message(WM_LBUTTONUP, 0, MAKELPARAM(12, 6));
        CHECK(clicks == 1);
        host.message(WM_DESTROY, 0, 0);
        CHECK(!action.XamlRoot() && !host.root);
        CHECK(DestroyWindow(hwnd));
    }

    void windows()
    {
        Host a({ 64, 32 }), b({ 64, 32 });
        controls::Border first, second;
        a.content(first);
        b.content(second);
        a.render();
        b.render();
        first.Width(20);
        CHECK(a.dirty && !b.dirty);
        a.close();
        second.Width(32);
        b.render();
        CHECK(second.ActualWidth() == 32 && !first.XamlRoot());
        b.close();
        Host c({ 64, 32 });
        c.content(first);
        c.render();
        CHECK(first.XamlRoot() == c.root && first.ActualWidth() == 20);
        int unloaded{};
        first.Unloaded([&](auto const&, auto const&) { ++unloaded; c.close(); });
        c.close();
        CHECK(unloaded == 1 && !first.XamlRoot());
    }
}

int wmain(int argc, wchar_t** argv) try
{
    if (argc == 3 && std::wstring_view(argv[1]) == L"--automation-client")
    {
        test::automation::inspect_window(reinterpret_cast<HWND>(std::stoull(argv[2])));
        return 0;
    }
    if (argc == 3 && std::wstring_view(argv[1]) == L"--stack-panel-client")
    {
        test::automation::inspect_stack_panel(reinterpret_cast<HWND>(std::stoull(argv[2])));
        return 0;
    }
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc > 2) return 2;
    init_apartment(apartment_type::single_threaded);
    auto queue = winrt::Microsoft::UI::Dispatching::DispatcherQueueController::CreateOnCurrentThread();
    attach_dispatcher(queue.DispatcherQueue());
    std::wstring_view group = argc == 2 ? argv[1] : L"all";
    bool ran{};
    auto run = [&](std::wstring_view name, auto test)
    {
        if (group == L"all" || group == name)
        {
            test();
            ran = true;
        }
    };
    run(L"values", []
    {
        tree();
        binding_path();
        implicit_style();
        std::puts("values passed");
    });
    run(L"layout", []
    {
        layout();
        grid_definition_markup();
        transform_collection_markup();
        animation_values();
        coordinate_space();
        panel_layout();
        text_layout();
        bitmap_layout();
        device_recreation();
        std::puts("layout passed");
    });
    run(L"input", []
    {
        reentrant_route();
        tab_navigation();
        interaction();
        attached_interactions();
        window_messages();
        pointer_history();
        std::puts("input passed");
    });
    run(L"automation", []
    {
        automation_client();
        accessibility();
        std::puts("automation passed");
    });
    run(L"controls", []
    {
        scrolling();
        icon_sources();
        presenter();
        phone_contracts();
        navigation_controls();
        std::puts("controls passed");
    });
    run(L"path-fixture", path_fixture);
    run(L"nested-style-fixture", nested_style_fixture);
    run(L"hit-test-fixture", hit_test_fixture);
    run(L"easing-samples", easing_samples);
    easing_function_tests(run);
    visual_transition_tests(run);
    adaptive_qualifier_tests(run);
    relative_panel_tests(run);
    stack_panel_tests(run);
    stack_panel_rendering_tests(run);
    stack_panel_list_tests(run);
    grid_layout_tests(run);
    // The legacy suite already excludes this case from its default run.
    if (group == L"grid-definition-maximum")
        run(L"grid-definition-maximum", [] { grid_definition_limit("VerifyMaxWidthAndMaxHeight", 50); });
    grid_rendering_tests(run);
    control_tree_tests(run);
    content_presenter_tests(run);
    text_highlight_merge_tests(run);
    focus_selection_tests(run);
    access_key_parser_tests(run);
    run(L"archived-xbf", archived_xbf);
    run(L"embedded-xbf", embedded_xbf);
    run(L"xaml-literal-compatibility", xaml_literal_compatibility);
    color_conversion_tests(run);
    binding_helper_setter_tests(run);
    run(L"platform-enum-markup", platform_enum_markup);
    run(L"tab-selection", tab_selection_with_tear_out);
    run(L"flyout-light-dismiss", flyout_light_dismiss);
    run(L"navigation-overflow", navigation_overflow);
    run(L"roots", []
    {
        std::barrier sync(2);
        std::exception_ptr error;
        std::thread other([&]
        {
            init_apartment(apartment_type::single_threaded);
            try
            {
                Host d({ 40, 30 });
                controls::Border border;
                d.content(border);
                sync.arrive_and_wait();
                d.render();
                CHECK(border.ActualWidth() == 40);
                sync.arrive_and_wait();
            }
            catch (...) { error = std::current_exception(); sync.arrive_and_drop(); }
            shutdown_thread();
            uninit_apartment();
        });
        sync.arrive_and_wait();
        windows();
        sync.arrive_and_wait();
        other.join();
        if (error) std::rethrow_exception(error);
        windows();
        // Exercise concurrent final release on two additional UI apartments.
        auto closeTogether = [&]
        {
            init_apartment(apartment_type::single_threaded);
            windows();
            sync.arrive_and_wait();
            shutdown_thread();
            uninit_apartment();
        };
        std::thread left(closeTogether), right(closeTogether);
        left.join();
        right.join();
        std::puts("independent roots and UI threads passed");
    });
    queue.ShutdownQueue();
    queue = nullptr;
    shutdown_thread();
    release_identifiers();
    clear_factory_cache();
    uninit_apartment();
    if (!ran) std::fprintf(stderr, "Unknown integration test group\n");
    return ran ? 0 : 2;
}
catch (winrt::hresult_error const& error)
{
    std::fprintf(stderr, "HRESULT %08X %ls\n", unsigned(error.code()), error.message().c_str());
    return 1;
}
