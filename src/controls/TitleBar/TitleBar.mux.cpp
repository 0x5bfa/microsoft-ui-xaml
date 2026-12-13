// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/TitleBar/TitleBar.mux.h"
#include "controls/TitleBarAutomationPeer/TitleBarAutomationPeer.mux.h"
#include "controls/InfoBar/BarResources.h"
#include "Controls.TitleBarTemplateSettings.mux.g.h"
#include <winrt/Microsoft.UI.Content.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TitleBar::TitleBar()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::TitleBar>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(TemplateSettingsDescriptor, Controls::TitleBarTemplateSettings{});
        initialize(IsTabStopDescriptor, box_value(false));
        SizeChanged([weak = get_weak()](auto const&, Xaml::SizeChangedEventArgs const& args)
        {
            if (auto owner = weak.get()) owner->resized(args.NewSize().Width);
        });
        LayoutUpdated([weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->layout();
        });
    }

    TitleBar::~TitleBar() { disconnect(); }

    TitleBar::Peer TitleBar::OnCreateAutomationPeer()
    {
        return Controls::TitleBarAutomationPeer(self().as<Controls::TitleBar>());
    }

    TitleBar::Visual TitleBar::default_content()
    {
        Controls::Grid grid;
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        grid.Name(L"PART_LayoutRoot");
        template_binding(grid, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        for (int i = 0; i < 12; ++i)
        {
            Controls::ColumnDefinition column;
            if (i == 0 || i == 4 || i == 10 || i == 11)
                column.Width({ i == 0 ? 2. : i == 4 ? 14. : i == 10 ? 48. : 0., GridUnitType::Pixel });
            else column.Width({ 1, i == 8 ? GridUnitType::Star : GridUnitType::Auto });
            grid.ColumnDefinitions().Append(column);
        }
        auto add = [&](Element const& part, hstring const& name, int index)
        {
            part.Name(name);
            Controls::Grid::SetColumn(part, index);
            grid.Children().Append(part);
        };
        for (int i = 0; i < 2; ++i)
        {
            Controls::Button part;
            part.Width(40);
            Controls::FontIcon glyph;
            glyph.Glyph(i ? L"\xE700" : L"\xE72B");
            glyph.FontSize(16);
            glyph.MirroredWhenRightToLeft(true);
            part.Content(glyph);
            if (!i) template_binding(part, Controls::Control::IsEnabledProperty(), IsBackButtonEnabledProperty());
            add(part, i ? L"PART_PaneToggleButton" : L"PART_BackButton", i + 1);
        }

        Controls::Viewbox box;
        box.MaxWidth(16);
        box.MaxHeight(16);
        box.VerticalAlignment(Xaml::VerticalAlignment::Center);
        box.Margin({ 0, 0, 16, 0 });
        add(box, L"PART_Icon", 5);
        for (int i = 0; i < 2; ++i)
        {
            Controls::TextBlock label;
            label.FontSize(12);
            label.VerticalAlignment(Xaml::VerticalAlignment::Center);
            label.Margin({ 0, 0, i ? 16. : 8., 0 });
            label.TextTrimming(Xaml::TextTrimming::CharacterEllipsis);
            template_binding(label, Controls::TextBlock::TextProperty(), i ? SubtitleProperty() : TitleProperty());
            template_binding(label, Controls::TextBlock::ForegroundProperty(), ForegroundProperty());
            add(label, i ? L"PART_SubtitleText" : L"PART_TitleText", i + 6);
        }
        for (int i = 0; i < 3; ++i)
        {
            Controls::ContentPresenter part;
            part.VerticalAlignment(Xaml::VerticalAlignment::Center);
            template_binding(part, Controls::ContentPresenter::ContentProperty(),
                !i ? LeftHeaderProperty() : i == 1 ? ContentProperty() : RightHeaderProperty());
            if (i == 1)
            {
                Controls::Grid area;
                part.Name(L"PART_ContentPresenter");
                area.Children().Append(part);
                add(area, L"PART_ContentPresenterGrid", 8);
            }
            else
            {
                part.HorizontalAlignment(i ? Xaml::HorizontalAlignment::Right : Xaml::HorizontalAlignment::Left);
                add(part, i ? L"PART_RightHeaderPresenter" : L"PART_LeftHeaderPresenter", i ? 9 : 3);
            }
        }
        return grid;
    }

    void TitleBar::button(bool back)
    {
        auto part = GetTemplateChild(back ? L"PART_BackButton" : L"PART_PaneToggleButton").try_as<Controls::Button>();
        auto& click = back ? backClick : paneClick;
        if (!part || click) return;

        click = part.Click(auto_revoke, [weak = get_weak(), back](auto const&, auto const&)
        {
            if (auto owner = weak.get())
            {
                using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::TitleBar, Object>;
                owner->raise<Handler>(back ? L"Microsoft.UI.Xaml.Controls.TitleBar.BackRequested" :
                    L"Microsoft.UI.Xaml.Controls.TitleBar.PaneToggleRequested", owner->self().as<Controls::TitleBar>(), Object{ nullptr });
            }
        });
        auto name = back ? bar_resource(L"NavigationBackButtonName", L"Back") :
            bar_resource(L"NavigationButtonToggleName", L"Toggle navigation");
        using AP = Automation::AutomationProperties;
        if (AP::GetName(part).empty()) AP::SetName(part, name);
        Controls::ToolTip tip;
        tip.Content(box_value(back ? bar_resource(L"NavigationBackButtonToolTip", L"Back") : name));
        Controls::ToolTipService::SetToolTip(part, tip);
    }

    void TitleBar::icon()
    {
        auto source = IconSource();
        auto value = source ? source.CreateIconElement() : nullptr;
        TemplateSettings().IconElement(value);
        if (!Template())
            if (auto box = GetTemplateChild(L"PART_Icon").try_as<Controls::Viewbox>()) box.Child(value);
    }

    void TitleBar::OnApplyTemplate()
    {
        backClick.revoke();
        paneClick.revoke();
        compactWidth = 0;
        dirtyRegions = true;
        icon();
        attach_window();
        padding();
    }

    void TitleBar::update_state(bool transitions)
    {
        if (!applied) return;
        bool fallback = !Template();
        bool expanded = LeftHeader() || Content() || RightHeader();
        bool inset = IsBackButtonVisible() != IsPaneToggleButtonVisible();
        if (IsBackButtonVisible()) button(true);
        if (IsPaneToggleButtonVisible()) button(false);
        auto state = [&](wchar_t const* group, wchar_t const* name, bool shown, bool dim = true)
        {
            auto suffix = !shown ? L"Collapsed" : inactive && dim ? L"Deactivated" : L"Visible";
            go_to_state(hstring(group) + suffix, transitions);
            if (fallback)
            {
                if (auto part = GetTemplateChild(name).try_as<Element>())
                {
                    part.Visibility(shown ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
                    part.Opacity(inactive && dim ? .5 : 1.);
                }
            }
        };
        state(L"BackButton", L"PART_BackButton", IsBackButtonVisible(), IsBackButtonEnabled());
        state(L"PaneToggleButton", L"PART_PaneToggleButton", IsPaneToggleButtonVisible());
        state(L"Icon", L"PART_Icon", !!IconSource());
        state(L"TitleText", L"PART_TitleText", !compactWidth && !Title().empty());
        state(L"SubtitleText", L"PART_SubtitleText", !compactWidth && !Subtitle().empty());
        state(L"LeftHeader", L"PART_LeftHeaderPresenter", !!LeftHeader());
        state(L"Content", L"PART_ContentPresenter", !!Content());
        state(L"RightHeader", L"PART_RightHeaderPresenter", !!RightHeader());
        go_to_state(expanded ? L"ExpandedHeight" : L"CompactHeight", transitions);
        go_to_state(inset ? L"NegativeInsetSpacing" : L"DefaultSpacing", transitions);
        go_to_state(compactWidth ? L"Compact" : L"Expanded", transitions);
        if (fallback)
        {
            if (auto grid = visual.get().try_as<Controls::Grid>())
            {
                grid.Height(expanded ? 48. : 32.);
                grid.ColumnDefinitions().GetAt(4).Width({ inset ? 2. : 14., GridUnitType::Pixel });
            }
            if (auto part = GetTemplateChild(L"PART_ContentPresenter").try_as<Element>())
            {
                part.HorizontalAlignment(compactWidth ? Xaml::HorizontalAlignment::Left : Xaml::HorizontalAlignment::Center);
                part.Margin({ 0, 0, compactWidth ? 16. : 0., 0 });
            }
        }
    }

    void TitleBar::padding()
    {
        if (!window) return;
        auto bar = window.TitleBar();
        if (!bar) return;
        auto left = bar.LeftInset(), right = bar.RightInset();
        if (FlowDirection() == Xaml::FlowDirection::RightToLeft) std::swap(left, right);
        auto adjust = [&](wchar_t const* name, int index, double width)
        {
            auto part = GetTemplateChild(name).try_as<Controls::ColumnDefinition>();
            if (!part && !Template())
                if (auto grid = visual.get().try_as<Controls::Grid>()) part = grid.ColumnDefinitions().GetAt(index);
            if (part) part.Width({ width, GridUnitType::Pixel });
        };
        adjust(L"LeftPaddingColumn", 0, left);
        adjust(L"RightPaddingColumn", 11, right);
    }

    void TitleBar::resized(float width)
    {
        dirtyRegions = true;
        if (!Content()) return;
        auto area = GetTemplateChild(L"PART_ContentPresenter").try_as<Element>();
        auto grid = GetTemplateChild(L"PART_ContentPresenterGrid").try_as<Element>();
        if (!area || !grid) return;
        if (!compactWidth && area.DesiredSize().Width >= grid.ActualWidth()) compactWidth = width;
        else if (compactWidth && width >= compactWidth) compactWidth = 0;
        else return;
        update_state(false);
    }

    void TitleBar::replaced(Property const& key, Object const& old, Object const& value)
    {
        Control::replaced(key, old, value);
        if (!applied) return;
        if (&key == &VisibilityDescriptor) regions();
        else if (&key == &FlowDirectionDescriptor) padding();
        else if (&key == &TitleDescriptor) sync_title();
        else if (&key == &IconSourceDescriptor) icon();
        else if (&key == &ContentDescriptor) compactWidth = 0;
        else if (&key != &SubtitleDescriptor && &key != &LeftHeaderDescriptor && &key != &RightHeaderDescriptor &&
            &key != &IsBackButtonVisibleDescriptor && &key != &IsBackButtonEnabledDescriptor &&
            &key != &IsPaneToggleButtonVisibleDescriptor && &key != &AutoRefreshDragRegionsDescriptor) return;
        dirtyRegions = true;
        update_state(false);
        InvalidateArrange();
    }

    void TitleBar::changing_root(bool live)
    {
        disconnect();
        Control::changing_root(live);
    }

    void TitleBar::sync_title()
    {
        if (!window) return;
        auto title = Title();
        if (!title.empty())
        {
            if (window.Title() != title) window.Title(title);
        }
        else if (!appliedTitle.empty() && window.Title() == appliedTitle) window.Title(originalTitle);
        appliedTitle = title;
    }

    void TitleBar::attach_window()
    {
        auto root = XamlRoot();
        if (!root) return;
        auto environment = root.ContentIslandEnvironment();
        if (!environment) return;
        auto id = environment.AppWindowId();
        if (window && id == window.Id()) return;
        disconnect();
        if (!id.Value) return;
        window = UI::Windowing::AppWindow::GetFromWindowId(id);
        if (!window) return;
        originalTitle = window.Title();
        sync_title();
        pointer = UI::Input::InputNonClientPointerSource::GetForWindowId(id);
        activation = UI::Input::InputActivationListener::GetForWindowId(id);
        if (activation)
        {
            inactive = activation.State() == UI::Input::InputActivationState::Deactivated;
            activationChanged = activation.InputActivationChanged(auto_revoke, [weak = get_weak()](auto const& sender, auto const&)
            {
                if (auto owner = weak.get())
                {
                    owner->inactive = sender.State() == UI::Input::InputActivationState::Deactivated;
                    owner->update_state(false);
                    owner->regions(true);
                }
            });
        }
        // AppWindow can discard the icon region while handling non-client input.
        if (pointer)
            rectChanged = pointer.WindowRectChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get())
                {
                    owner->padding();
                    owner->regions(true);
                }
            });
        padding();
        update_state(false);
    }

    void TitleBar::disconnect() noexcept
    {
        rectChanged.revoke();
        activationChanged.revoke();
        try { unwatch(); } catch (hresult_error const&) {}
        try { publish(Kind::Passthrough, passthrough, {}); } catch (hresult_error const&) {}
        try { publish(Kind::Icon, icons, {}); } catch (hresult_error const&) {}
        try
        {
            if (window && !appliedTitle.empty() && window.Title() == appliedTitle) window.Title(originalTitle);
        }
        catch (hresult_error const&) {} // The native window may already have closed.
        passthrough.clear();
        icons.clear();
        window = nullptr;
        pointer = nullptr;
        activation = nullptr;
        appliedTitle.clear();
        originalTitle.clear();
        inactive = false;
        dirtyRegions = true;
    }

    void TitleBar::unwatch()
    {
        for (auto const& [ref, token] : watched)
            if (auto part = ref.get()) part.UnregisterPropertyChangedCallback(IsDragRegionProperty(), token);
        watched.clear();
        interactive.clear();
    }

    void TitleBar::collect(Visual const& part, bool drag)
    {
        if (!part) return;
        auto token = part.RegisterPropertyChangedCallback(IsDragRegionProperty(), [weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get())
            {
                owner->dirtyRegions = true;
                owner->layout();
            }
        });
        watched.emplace_back(make_weak(part), token);
        if (part.Visibility() != Xaml::Visibility::Visible || !part.IsHitTestVisible()) return;
        auto control = part.try_as<Controls::Control>();
        if (auto explicitDrag = GetIsDragRegion(part))
        {
            if (!explicitDrag.Value())
            {
                if (part.try_as<Element>()) interactive.emplace_back(part);
                return;
            }
            if (control) return;
            drag = true;
        }
        if (!drag && control && control.IsEnabled())
        {
            interactive.emplace_back(part);
            return;
        }
        for (auto const& child : node(part).children()) collect(child, drag);
    }

    void TitleBar::layout()
    {
        if (!applied || refreshing) return;
        attach_window();
        if (!pointer) return;
        if (dirtyRegions || AutoRefreshDragRegions())
        {
            unwatch();
            auto include = [&](wchar_t const* name)
            {
                if (auto item = GetTemplateChild(name).try_as<Visual>()) interactive.emplace_back(item);
            };
            if (IsBackButtonVisible() && IsBackButtonEnabled()) include(L"PART_BackButton");
            if (IsPaneToggleButtonVisible()) include(L"PART_PaneToggleButton");
            if (LeftHeader()) include(L"PART_LeftHeaderPresenter");
            if (Content()) collect(GetTemplateChild(L"PART_ContentPresenter").try_as<Visual>(), false);
            if (RightHeader()) include(L"PART_RightHeaderPresenter");
            dirtyRegions = false;
        }
        regions();
    }

    void TitleBar::RecomputeDragRegions()
    {
        UpdateLayout();
        dirtyRegions = true;
        layout();
    }

    void TitleBar::regions(bool refreshIcon)
    {
        auto root = XamlRoot();
        if (!pointer || !root || refreshing) return;
        refreshing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ refreshing };
        auto append = [scale = root.RasterizationScale()](std::vector<Pixels>& rects, Visual const& part)
        {
            if (!part || part.Visibility() != Xaml::Visibility::Visible) return;
            auto size = part.RenderSize();
            auto bounds = part.TransformToVisual(nullptr).TransformBounds({ 0, 0, size.Width, size.Height });
            auto pixel = [scale](float x) { return int32_t(std::clamp(x * scale, double(INT_MIN), double(INT_MAX))); };
            Pixels r{ pixel(bounds.X), pixel(bounds.Y), pixel(bounds.Width), pixel(bounds.Height) };
            if ((r.X >= 0 || r.Y >= 0) && r.Width > 0 && r.Height > 0) rects.push_back(r);
        };
        std::vector<Pixels> next, iconRects;
        if (Visibility() == Xaml::Visibility::Visible)
        {
            for (auto const& item : interactive) append(next, item.get());
            if (IconSource()) append(iconRects, GetTemplateChild(L"PART_Icon").try_as<Visual>());
        }
        publish(Kind::Passthrough, passthrough, std::move(next));
        publish(Kind::Icon, icons, std::move(iconRects), refreshIcon);
    }

    void TitleBar::publish(Kind kind, std::vector<Pixels>& previous, std::vector<Pixels> next, bool force)
    {
        if (!pointer || (previous == next && (!force || next.empty()))) return;
        auto current = pointer.GetRegionRects(kind);
        std::vector<Pixels> rects(current.begin(), current.end());
        // The application and other controls can contribute regions on the same window.
        for (auto const& old : previous)
            if (auto found = std::find(rects.begin(), rects.end(), old); found != rects.end()) rects.erase(found);
        rects.insert(rects.end(), next.begin(), next.end());
        if (rects.empty()) pointer.ClearRegionRects(kind);
        else pointer.SetRegionRects(kind, rects);
        previous = std::move(next);
    }
}
