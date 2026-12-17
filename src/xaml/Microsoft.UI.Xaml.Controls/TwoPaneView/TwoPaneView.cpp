// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TwoPaneView/TwoPaneView.h"
#include "xaml/Microsoft.UI.Private.Controls/DisplayRegionHelperTestApi/DisplayRegionHelperTestApi.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewer.h"
#include "xaml/Microsoft.UI.Xaml/VisualState/VisualState.h"
#include "xaml/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.h"
#include <winrt/Windows.UI.ViewManagement.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Simulation = UI::Private::Controls::implementation::DisplayRegionHelperTestApi;
        using Orientation = Controls::TwoPaneViewMode;
        using Wide = Controls::TwoPaneViewWideModeConfiguration;
        using Tall = Controls::TwoPaneViewTallModeConfiguration;
        using Rect = mux::runtime::Rect;
        constexpr wchar_t const* columnNames[]{ L"PART_ColumnLeft", L"PART_ColumnMiddle", L"PART_ColumnRight" };
        constexpr wchar_t const* rowNames[]{ L"PART_RowTop", L"PART_RowMiddle", L"PART_RowBottom" };
        constexpr wchar_t const* modeNames[]{ L"", L"ViewMode_OneOnly", L"ViewMode_TwoOnly", L"ViewMode_LeftRight",
            L"ViewMode_RightLeft", L"ViewMode_TopBottom", L"ViewMode_BottomTop" };
        struct Regions
        {
            Orientation mode{};
            Rect first{}, second{};
        };

        Regions display_regions()
        {
            if (Simulation::SimulateDisplayRegions())
            {
                auto mode = Simulation::SimulateMode();
                if (mode == Orientation::Wide) return { mode, { 0, 0, 300, 400 }, { 312, 0, 300, 400 } };
                if (mode == Orientation::Tall) return { mode, { 0, 0, 400, 300 }, { 0, 312, 400, 300 } };
                return {};
            }
            if (!winrt::Windows::UI::Core::CoreWindow::GetForCurrentThread()) return {};
            using View = winrt::Windows::UI::ViewManagement::ApplicationView;
            View view{ nullptr };
            try { view = View::GetForCurrentView(); }
            catch (hresult_error const&) { return {}; }
            // The SDK predates the Spanning enumerator and exposes it as 2.
            if (!view || int(view.ViewMode()) != 2) return {};
            auto spanning = view.try_as<Controls::IApplicationViewSpanningRects>();
            if (!spanning) return {};
            auto rects = spanning.GetSpanningRects();
            if (rects.Size() != 2) return {};
            auto a = rects.GetAt(0), b = rects.GetAt(1);
            if (a.X < b.X && a.Y == b.Y) return { Orientation::Wide, a, b };
            if (a.X == b.X && a.Y < b.Y) return { Orientation::Tall, a, b };
            return {};
        }

        void size_presenter(Controls::ScrollViewer const& viewer)
        {
            auto part = get_self<ScrollViewer>(viewer)->GetTemplateChild(L"ScrollContentPresenter");
            if (auto presenter = part.try_as<Controls::ScrollContentPresenter>())
                presenter.SizesContentToTemplatedParent(true);
        }
    }

    TwoPaneView::TwoPaneView()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::TwoPaneView>())));
        initialize(IsTabStopDescriptor, box_value(false));
    }

    TwoPaneView::Visual TwoPaneView::default_content()
    {
        Controls::Grid grid;
        auto scope = get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>());
        scope->scopeRoot = true;
        grid.Name(L"RootGrid");
        template_binding(grid, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        Xaml::VisualStateGroup states;
        get_self<Xaml::implementation::VisualStateGroup>(states)->name = L"ModeStates";
        for (auto mode : { Layout::LeftRight, Layout::RightLeft, Layout::TopBottom, Layout::BottomTop,
            Layout::OneOnly, Layout::TwoOnly })
        {
            Xaml::VisualState state;
            get_self<Xaml::implementation::VisualState>(state)->name = modeNames[int(mode)];
            states.States().Append(state);
        }
        Xaml::VisualStateManager::GetVisualStateGroups(grid).Append(states);
        for (int i = 0; i < 3; ++i)
        {
            Controls::ColumnDefinition column;
            Controls::RowDefinition row;
            grid.ColumnDefinitions().Append(column);
            grid.RowDefinitions().Append(row);
            scope->namedObjects[columnNames[i]] = [weak = make_weak(column)]() -> Object { return weak.get(); };
            scope->namedObjects[rowNames[i]] = [weak = make_weak(row)]() -> Object { return weak.get(); };
        }
        for (int i = 0; i < 2; ++i)
        {
            Controls::ScrollViewer viewer;
            viewer.Name(i ? L"PART_Pane2ScrollViewer" : L"PART_Pane1ScrollViewer");
            viewer.VerticalScrollBarVisibility(ScrollBarVisibility::Auto);
            Controls::ContentPresenter presenter;
            template_binding(presenter, Controls::ContentPresenter::ContentProperty(), i ? Pane2Property() : Pane1Property());
            viewer.Content(presenter);
            grid.Children().Append(viewer);
        }
        return grid;
    }

    void TwoPaneView::OnApplyTemplate()
    {
        layout = Layout::None;
        auto grid = visual.get().try_as<Controls::Grid>();
        for (uint32_t i = 0; i < 3; ++i)
        {
            auto column = GetTemplateChild(columnNames[i]).try_as<Controls::ColumnDefinition>();
            auto row = GetTemplateChild(rowNames[i]).try_as<Controls::RowDefinition>();
            if (!column && grid && grid.ColumnDefinitions().Size() == 3) column = grid.ColumnDefinitions().GetAt(i);
            if (!row && grid && grid.RowDefinitions().Size() == 3) row = grid.RowDefinitions().GetAt(i);
            columns[i] = column;
            rows[i] = row;
        }
        for (uint32_t i = 0; i < 2; ++i)
        {
            loadedPane[i].revoke();
            auto viewer = GetTemplateChild(i ? L"PART_Pane2ScrollViewer" : L"PART_Pane1ScrollViewer").try_as<Controls::ScrollViewer>();
            if (!viewer && grid && !Template()) viewer = grid.Children().GetAt(i).try_as<Controls::ScrollViewer>();
            panes[i] = viewer;
            if (!viewer) continue;
            loadedPane[i] = viewer.Loaded(auto_revoke, [](Object const& sender, auto const&)
            {
                size_presenter(sender.as<Controls::ScrollViewer>());
            });
            if (viewer.IsLoaded()) size_presenter(viewer);
        }
        watch_root();
        update_mode(RenderSize());
    }

    void TwoPaneView::changing_root(bool live)
    {
        rootChanged.revoke();
        observed = {};
        Control::changing_root(live);
    }

    void TwoPaneView::watch_root()
    {
        auto current = XamlRoot();
        if (observed.get() == current) return;
        rootChanged.revoke();
        observed = current;
        if (current) rootChanged = current.Changed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->update_mode(owner->RenderSize());
        });
    }

    TwoPaneView::Size TwoPaneView::ArrangeOverride(Size const& size)
    {
        watch_root();
        update_mode(size);
        return Control::ArrangeOverride(size);
    }

    void TwoPaneView::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &MinWideModeWidthDescriptor || &key == &MinTallModeHeightDescriptor)
        {
            auto number = unbox_value<double>(next);
            if (!(number >= 0))
            {
                SetValue(mux::runtime::property(key), box_value(0.));
                return;
            }
        }
        if (&key == &PanePriorityDescriptor || &key == &Pane1LengthDescriptor || &key == &Pane2LengthDescriptor ||
            &key == &WideModeConfigurationDescriptor || &key == &TallModeConfigurationDescriptor ||
            &key == &MinWideModeWidthDescriptor || &key == &MinTallModeHeightDescriptor)
            update_mode(RenderSize());
    }

    void TwoPaneView::update_mode(Size size)
    {
        if (!applied) return;
        auto regions = display_regions();
        Rect bounds{ 0, 0, size.Width, size.Height };
        if (regions.mode != Orientation::SinglePane && XamlRoot())
        {
            auto window = XamlRoot().Content();
            if (Simulation::SimulateDisplayRegions())
            {
                for (auto parent = visual_parent(); parent; parent = node(parent).visual_parent())
                    if (auto fe = parent.try_as<Element>(); fe && fe.Name() == L"SimulatedWindow")
                    {
                        window = parent;
                        break;
                    }
            }
            bounds = TransformToVisual(window).TransformBounds(bounds);
        }
        auto first = regions.first, second = regions.second;
        bool across = regions.mode == Orientation::Wide && bounds.X < first.X + first.Width && bounds.X + bounds.Width > second.X;
        bool down = regions.mode == Orientation::Tall && bounds.Y < first.Y + first.Height && bounds.Y + bounds.Height > second.Y;
        auto next = PanePriority() == TwoPaneViewPriority::Pane1 ? Layout::OneOnly : Layout::TwoOnly;
        if (WideModeConfiguration() != Wide::SinglePane && (across || (!down && size.Width > MinWideModeWidth())))
            next = WideModeConfiguration() == Wide::LeftRight ? Layout::LeftRight : Layout::RightLeft;
        else if (TallModeConfiguration() != Tall::SinglePane && (down || (!across && size.Height > MinTallModeHeight())))
            next = TallModeConfiguration() == Tall::TopBottom ? Layout::TopBottom : Layout::BottomTop;

        bool wide = next == Layout::LeftRight || next == Layout::RightLeft;
        bool tall = next == Layout::TopBottom || next == Layout::BottomTop;
        bool reverse = next == Layout::RightLeft || next == Layout::BottomTop;
        auto start = reverse ? Pane2Length() : Pane1Length();
        auto end = reverse ? Pane1Length() : Pane2Length();
        auto pixel = [](double n) { return Xaml::GridLength{ std::max(0., n), GridUnitType::Pixel }; };
        Xaml::GridLength star{ 1, GridUnitType::Star };
        Xaml::GridLength widths[]{ wide ? start : star, pixel(0), wide ? end : pixel(0) };
        Xaml::GridLength heights[]{ tall ? start : star, pixel(0), tall ? end : pixel(0) };
        if (wide && across)
        {
            widths[0] = pixel(first.X + first.Width - bounds.X);
            widths[1] = pixel(second.X - first.X - first.Width);
            widths[2] = pixel(bounds.X + bounds.Width - second.X);
        }
        if (tall && down)
        {
            heights[0] = pixel(first.Y + first.Height - bounds.Y);
            heights[1] = pixel(second.Y - first.Y - first.Height);
            heights[2] = pixel(bounds.Y + bounds.Height - second.Y);
        }
        for (int i = 0; i < 3; ++i)
        {
            if (auto column = columns[i].get(); column && column.Width() != widths[i]) column.Width(widths[i]);
            if (auto row = rows[i].get(); row && row.Height() != heights[i]) row.Height(heights[i]);
        }
        if (layout == next) return;
        layout = next;
        bool changed = go_to_state(modeNames[int(next)], true);
        if (layout != next) return;
        if (!Template() || !changed)
        {
            for (int i = 0; i < 2; ++i)
            {
                auto viewer = panes[i].get();
                if (!viewer) continue;
                bool hidden = i ? next == Layout::OneOnly : next == Layout::TwoOnly;
                viewer.Visibility(hidden ? Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
                bool last = reverse != (i != 0);
                Controls::Grid::SetColumn(viewer, wide && last ? 2 : 0);
                Controls::Grid::SetRow(viewer, tall && last ? 2 : 0);
            }
        }
        auto mode = wide ? Orientation::Wide : tall ? Orientation::Tall : Orientation::SinglePane;
        if (layout != next || Mode() == mode) return;
        update(ModeDescriptor, Source::Inherited, box_value(mode));
        auto view = self().as<Controls::TwoPaneView>();
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::TwoPaneView, Object>>(
            L"Microsoft.UI.Xaml.Controls.TwoPaneView.ModeChanged", view, view);
    }

    double TwoPaneView::DefaultMinWideModeWidth() { return 641; }

    double TwoPaneView::DefaultMinTallModeHeight() { return 641; }

    Xaml::GridLength TwoPaneView::DefaultPane1Length() { return { 1, GridUnitType::Auto }; }

    Xaml::GridLength TwoPaneView::DefaultPane2Length() { return { 1, GridUnitType::Star }; }

    TwoPaneViewWideModeConfiguration TwoPaneView::DefaultWideModeConfiguration() { return TwoPaneViewWideModeConfiguration::LeftRight; }

    TwoPaneViewTallModeConfiguration TwoPaneView::DefaultTallModeConfiguration() { return TwoPaneViewTallModeConfiguration::TopBottom; }
}
