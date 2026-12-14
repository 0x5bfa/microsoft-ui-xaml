// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TabView/TabView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TabViewItem/TabViewItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TabView::Visual TabView::default_content()
    {
        using Grid = Controls::Grid;
        using Presenter = Controls::ContentPresenter;
        Grid root;
        for (auto unit : { GridUnitType::Auto, GridUnitType::Star })
        {
            Controls::RowDefinition row;
            row.Height({ 1, unit });
            root.RowDefinitions().Append(row);
        }
        Grid bar;
        bar.Name(L"TabContainerGrid");
        template_binding(bar, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        root.Children().Append(bar);
        for (int i = 0; i < 6; ++i)
        {
            Controls::ColumnDefinition definition;
            definition.Width({ 1, i == 5 ? GridUnitType::Star : GridUnitType::Auto });
            bar.ColumnDefinitions().Append(definition);
        }
        auto present = [&](wchar_t const* name, int32_t index, Identifier const& data, Identifier const& blueprint)
        {
            Presenter presenter;
            presenter.Name(name);
            template_binding(presenter, Presenter::ContentProperty(), data);
            template_binding(presenter, Presenter::ContentTemplateProperty(), blueprint);
            Grid::SetColumn(presenter, index);
            bar.Children().Append(presenter);
        };
        present(L"LeftContentPresenter", 0, TabStripHeaderProperty(), TabStripHeaderTemplateProperty());
        present(L"RightContentPresenter", 5, TabStripFooterProperty(), TabStripFooterTemplateProperty());
        auto scroll = [&](bool next)
        {
            Primitives::RepeatButton button;
            button.Name(next ? L"ScrollIncreaseButton" : L"ScrollDecreaseButton");
            button.Content(box_value(hstring(next ? L"\u203A" : L"\u2039")));
            button.Width(28);
            button.IsTabStop(false);
            button.Visibility(Xaml::Visibility::Collapsed);
            Grid::SetColumn(button, next ? 3 : 1);
            bar.Children().Append(button);
        };
        scroll(false);
        scroll(true);
        Primitives::TabViewListView list;
        list.Name(L"TabListView");
        list.MinHeight(36);
        template_binding(list, PaddingProperty(), PaddingProperty());
        Grid::SetColumn(list, 2);
        bar.Children().Append(list);
        Controls::Button button;
        button.Name(L"AddButton");
        button.Content(box_value(L"+"));
        button.Width(32);
        button.Height(28);
        button.VerticalAlignment(Xaml::VerticalAlignment::Center);
        Grid::SetColumn(button, 4);
        bar.Children().Append(button);
        Presenter content;
        content.Name(L"TabContentPresenter");
        template_binding(content, Presenter::BorderBrushProperty(), BorderBrushProperty());
        template_binding(content, Presenter::BorderThicknessProperty(), BorderThicknessProperty());
        template_binding(content, Presenter::CornerRadiusProperty(), CornerRadiusProperty());
        Grid::SetRow(content, 1);
        root.Children().Append(content);
        return root;
    }

    void TabView::connect_scroll()
    {
        auto view = strip.get();
        if (!view) return;
        auto scroll = get_self<ListViewBase>(view.as<Controls::ListViewBase>())->scroll_host();
        if (!scroll || scroll == scroller.get()) return;
        scroller = scroll;
        if (!Template()) scroll.HorizontalScrollBarVisibility(ScrollBarVisibility::Hidden);
        auto token = scroll.ViewChanged([weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->update_scroll();
        });
        detach.emplace_back([weak = scroller, token] { if (auto scroll = weak.get()) scroll.ViewChanged(token); });
        auto attach = [&](bool next)
        {
            hstring name = next ? L"ScrollIncreaseButton" : L"ScrollDecreaseButton";
            auto button = GetTemplateChild(name).try_as<Primitives::RepeatButton>();
            if (!button) button = scroll.FindName(name).try_as<Primitives::RepeatButton>();
            if (!button) return;
            (next ? increase : decrease) = button;
            auto label = next ? bar_resource(L"TabViewScrollIncreaseButtonTooltip", L"Scroll tab list forward") :
                bar_resource(L"TabViewScrollDecreaseButtonTooltip", L"Scroll tab list backward");
            if (Automation::AutomationProperties::GetName(button).empty())
                Automation::AutomationProperties::SetName(button, label);
            if (!Controls::ToolTipService::GetToolTip(button))
                Controls::ToolTipService::SetToolTip(button, box_value(label));
            auto click = button.Click([weak = scroller, next](auto const&, auto const&)
            {
                if (auto scroll = weak.get())
                    scroll.ScrollToHorizontalOffset(std::clamp(scroll.HorizontalOffset() + (next ? 50 : -50), 0.0,
                        std::max(0.0, scroll.ScrollableWidth())));
            });
            detach.emplace_back([weak = make_weak(button), click] { if (auto button = weak.get()) button.Click(click); });
        };
        attach(false);
        attach(true);
        update_scroll();
    }

    void TabView::update_scroll()
    {
        if (auto scroll = scroller.get())
        {
            auto start = decrease.get(), end = increase.get();
            auto visible = scroll.ScrollableWidth() > .1 ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed;
            if (start)
            {
                start.Visibility(visible);
                start.IsEnabled(scroll.HorizontalOffset() > .1);
            }
            if (end)
            {
                end.Visibility(visible);
                end.IsEnabled(scroll.HorizontalOffset() + .1 < scroll.ScrollableWidth());
            }
        }
    }

    TabView::Size TabView::MeasureOverride(Size const& size)
    {
        if (available != size.Width) delayResize = false;
        available = size.Width;
        update_widths();
        auto desired = Control::MeasureOverride(size);
        update_widths();
        return desired;
    }

    TabView::Size TabView::ArrangeOverride(Size const& size)
    {
        auto result = Control::ArrangeOverride(size);
        connect_scroll();
        update_scroll();
        if (CanTearOutTabs() && IsLoaded() && phase == Move::Idle) update_region();
        return result;
    }

    void TabView::tab_prepared(Tab const& tab)
    {
        auto row = get_self<TabViewItem>(tab);
        row->view = self().as<View>();
        row->update_width(tabWidth);
        row->update_state(false);
        if (tab == selected_tab()) update_content();
    }

    void TabView::update_widths()
    {
        auto view = strip.get();
        if (!view || resizing || phase != Move::Idle) return;
        resizing = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ resizing };
        auto count = int32_t(view.Items().Size());
        auto slots = count + int32_t(dragOver);
        auto theme = [&](wchar_t const* key, double fallback)
        {
            auto value = resource(key);
            return value ? unbox_value_or<double>(*value, fallback) : fallback;
        };
        auto minimum = theme(L"TabViewItemMinWidth", 48.0);
        auto maximum = std::max(minimum, theme(L"TabViewItemMaxWidth", 200.0));
        auto padding = Padding();
        auto space = available > 0 ? available : std::numeric_limits<double>::infinity();
        if (auto left = header.get()) space -= left.DesiredSize().Width;
        if (auto right = footer.get()) space -= right.DesiredSize().Width;
        if (auto button = add.get(); button && IsAddTabButtonVisible())
            space -= std::max(32.f, button.DesiredSize().Width);
        if (!Template() && space < minimum * slots + padding.Left + padding.Right) space -= 56;
        space = std::max(0.0, space);
        if (auto definition = column.get()) definition.MaxWidth(space);
        auto list = get_self<ListViewBase>(view.as<Controls::ListViewBase>());
        list->update(MaxWidthDescriptor, Source::Template, box_value(space));
        if (TabWidthMode() != TabViewWidthMode::Equal || !slots) tabWidth = 0;
        else if (!delayResize || !tabWidth)
            tabWidth = std::clamp((space - padding.Left - padding.Right) / slots, minimum, maximum);
        for (int32_t i = 0; i < count; ++i)
            if (auto tab = tab_at(i)) get_self<TabViewItem>(tab)->update_width(tabWidth);
        // Reserving the drop slot must preserve any local width on a custom strip.
        if (dragOver)
            list->update(MinWidthDescriptor, Source::Coercion, box_value(std::min(space, (tabWidth > 0 ? tabWidth : minimum) * slots)));
        else list->update(MinWidthDescriptor, Source::Coercion, std::nullopt);
    }

    void TabView::update_states()
    {
        auto view = strip.get();
        if (!view) return;
        auto index = SelectedIndex();
        bool active = !!dragging.get() || view.IsDragSource();
        if (Template())
        {
            using States = Xaml::VisualStateManager;
            States::GoToState(self().as<Controls::Control>(), active ? L"SingleBottomBorderLine" : L"NormalBottomBorderLine", false);
            States::GoToState(view, active ? L"NoBottomBorderLine" : L"NormalBottomBorderLine", false);
            if (auto scroll = scroller.get()) States::GoToState(scroll, active ? L"NoBottomBorderLine" : L"NormalBottomBorderLine", false);
        }
        for (int32_t i = 0; i < int32_t(view.Items().Size()); ++i)
        {
            auto row = tab_at(i);
            if (!row) continue;
            auto next = tab_at(i + 1);
            auto state = active || i == index ? L"NoBottomBorderLine" : i == index - 1 ? L"LeftOfSelectedTab" :
                index >= 0 && i == index + 1 ? L"RightOfSelectedTab" : L"NormalBottomBorderLine";
            bool show = i != index && i + 1 != index && (!next || !get_self<TabViewItem>(next)->pointer_over());
            get_self<TabViewItem>(row)->adjacent(state, show, row == dragging.get());
        }
    }
}
