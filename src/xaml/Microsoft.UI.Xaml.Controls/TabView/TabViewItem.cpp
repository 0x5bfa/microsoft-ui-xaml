// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml/VisualState/VisualState.h"
#include "xaml/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TabViewItem::TabViewItem()
    {
        initialize(TabViewTemplateSettingsDescriptor,
            make_self<TabViewItemTemplateSettings>().as<Controls::TabViewItemTemplateSettings>());
    }

    TabViewItem::Peer TabViewItem::OnCreateAutomationPeer()
    {
        return Automation::Peers::TabViewItemAutomationPeer(self().as<Tab>());
    }

    void TabViewItem::paint(Surface& surface, Rect const& bounds, double opacity)
    {
        // The tab template draws selection with a curved background instead of a list indicator.
        Control::paint(surface, bounds, opacity);
    }

    TabViewItem::Visual TabViewItem::default_content()
    {
        // The selected page is presented by TabView. Only the header belongs
        // in the strip, including when the page itself is a UIElement.
        if (auto current = visual.get()) return current;
        using Grid = Controls::Grid;
        Grid layout;
        layout.Name(L"LayoutRoot");
        auto group = [&](hstring const& name, std::initializer_list<wchar_t const*> names)
        {
            Xaml::VisualStateGroup states;
            get_self<Xaml::implementation::VisualStateGroup>(states)->name = name;
            for (auto item : names)
            {
                Xaml::VisualState state;
                get_self<Xaml::implementation::VisualState>(state)->name = item;
                states.States().Append(state);
            }
            Xaml::VisualStateManager::GetVisualStateGroups(layout).Append(states);
        };
        group(L"CommonStates", { L"Normal", L"PointerOver", L"Pressed", L"Selected", L"PressedSelected", L"PointerOverSelected" });
        group(L"DisabledStates", { L"Enabled", L"Disabled" });
        group(L"IconStates", { L"Icon", L"NoIcon" });
        group(L"TabWidthModes", { L"StandardWidth", L"Compact" });
        group(L"CloseIconStates", { L"CloseButtonVisible", L"CloseButtonCollapsed" });
        group(L"", { L"ForegroundNotSet", L"ForegroundSet" });
        group(L"", { L"NormalBottomBorderLine", L"LeftOfSelectedTab", L"RightOfSelectedTab", L"NoBottomBorderLine" });
        group(L"", { L"DragDropVisualVisible", L"DragDropVisualNotVisible" });

        auto brush = [&](hstring const& name, winrt::Windows::UI::Color fallback) -> Media::Brush
        {
            if (auto value = resource(name))
                if (auto color = value->try_as<Media::Brush>()) return color;
            return Media::SolidColorBrush(fallback);
        };
        Controls::Border bottom;
        bottom.Name(L"BottomBorderLine");
        bottom.VerticalAlignment(Xaml::VerticalAlignment::Bottom);
        bottom.Height(1);
        bottom.Background(brush(L"TabViewBorderBrush", { 48, 128, 128, 128 }));
        layout.Children().Append(bottom);
        bottomLine = bottom;

        // Keep the geometry out of the measure pass. Its width depends on the arranged tab.
        Controls::Canvas canvas;
        Shapes::Path path;
        path.Name(L"SelectedBackgroundPath");
        path.Fill(brush(L"TabViewItemHeaderBackgroundSelected", { 64, 128, 128, 128 }));
        path.Margin({ -4, 0, -4, 0 });
        path.Visibility(Xaml::Visibility::Collapsed);
        path.Data(TabViewTemplateSettings().TabGeometry());
        canvas.Children().Append(path);
        layout.Children().Append(canvas);
        Grid drag;
        drag.Name(L"TabDragVisualContainer");
        drag.Visibility(Xaml::Visibility::Collapsed);
        drag.Background(brush(L"TabViewItemHeaderDragBackground", { 96, 128, 128, 128 }));
        layout.Children().Append(drag);
        dragVisual = drag;

        Grid root;
        root.Name(L"TabContainer");
        tabContainer = root;
        if (auto value = resource(L"TabViewItemHeaderBackground"))
            if (auto color = value->try_as<Media::Brush>()) update(BackgroundDescriptor, Source::Inherited, color);
        template_binding(root, Controls::Panel::BackgroundProperty(), BackgroundProperty());
        root.MinHeight(36);
        root.Padding({ 10, 0, 4, 0 });
        for (auto unit : { GridUnitType::Auto, GridUnitType::Star, GridUnitType::Auto, GridUnitType::Auto })
        {
            Controls::ColumnDefinition column;
            column.Width({ 1, unit });
            root.ColumnDefinitions().Append(column);
        }
        Controls::ContentControl icon;
        icon.Name(L"IconControl");
        icon.IsTabStop(false);
        icon.VerticalAlignment(Xaml::VerticalAlignment::Center);
        icon.Margin({ 0, 0, 8, 0 });
        iconHost = icon;
        root.Children().Append(icon);
        Controls::ContentPresenter header;
        header.Name(L"ContentPresenter");
        header.VerticalAlignment(Xaml::VerticalAlignment::Center);
        Grid::SetColumn(header, 1);
        root.Children().Append(header);
        Button close;
        close.Name(L"CloseButton");
        close.Content(box_value(L"\u00D7"));
        close.Width(24);
        close.Height(24);
        close.IsTabStop(false);
        close.VerticalAlignment(Xaml::VerticalAlignment::Center);
        Grid::SetColumn(close, 2);
        root.Children().Append(close);
        Controls::Border line;
        line.Name(L"TabSeparator");
        line.Width(1);
        line.Height(16);
        line.VerticalAlignment(Xaml::VerticalAlignment::Center);
        line.Background(brush(L"TabViewItemSeparator", { 72, 128, 128, 128 }));
        Grid::SetColumn(line, 3);
        root.Children().Append(line);
        layout.Children().Append(root);
        return layout;
    }

    void TabViewItem::OnApplyTemplate()
    {
        ListViewItem::OnApplyTemplate();
        if (auto previous = closeButton.get()) previous.Click(clickToken);
        if (Template())
        {
            iconHost = nullptr;
            tabContainer = nullptr;
            dragVisual = nullptr;
            bottomLine = nullptr;
        }
        headerHost = GetTemplateChild(L"ContentPresenter").try_as<Controls::ContentPresenter>();
        backgroundPath = GetTemplateChild(L"SelectedBackgroundPath").try_as<Visual>();
        separator = GetTemplateChild(L"TabSeparator").try_as<Visual>();
        closeButton = GetTemplateChild(L"CloseButton").try_as<Button>();
        if (auto close = closeButton.get())
        {
            if (Automation::AutomationProperties::GetName(close).empty())
                Automation::AutomationProperties::SetName(close, bar_resource(L"TabViewCloseButtonName", L"Close Tab"));
            if (!Controls::ToolTipService::GetToolTip(close))
                Controls::ToolTipService::SetToolTip(close, box_value(bar_resource(L"TabViewCloseButtonTooltipWithKA", L"Close tab (Ctrl+F4)")));
            clickToken = close.Click([weak = get_weak()](auto const&, auto const&)
            {
                if (auto tab = weak.get()) tab->request_close();
            });
        }
        refresh_header();
        update_state(false);
        if (auto parent = view.get()) get_self<TabView>(parent)->update_states();
    }

    void TabViewItem::refresh_header()
    {
        if (auto presenter = headerHost.get())
        {
            presenter.ContentTemplate(HeaderTemplate());
            presenter.Content(Header());
        }
        if (auto icon = iconHost.get()) icon.Content(TabViewTemplateSettings().IconElement());
        if (!applied) return;
        if (!tooltipSet)
        {
            tooltipSet = true;
            if (!Controls::ToolTipService::GetToolTip(self()))
            {
                Controls::ToolTip tip;
                tip.Placement(Primitives::PlacementMode::Mouse);
                Controls::ToolTipService::SetToolTip(self(), tip);
                tooltip = tip;
            }
        }
        if (auto tip = tooltip.get())
        {
            auto text = Header().try_as<hstring>();
            bool show = text && !text->empty();
            tip.Content(show ? Header() : nullptr);
            tip.IsEnabled(show);
        }
    }

    void TabViewItem::update_width(double width)
    {
        if (width > 0) update(WidthDescriptor, Source::Template, box_value(width));
        else update(WidthDescriptor, Source::Template, std::nullopt);
    }

    void TabViewItem::adjacent(wchar_t const* state, bool show, bool dragging)
    {
        if (auto line = separator.get()) line.Opacity(show && !pointer_over() && !is_pressed() ? 1.0 : 0.0);
        if (auto bottom = bottomLine.get())
        {
            std::wstring_view position{ state };
            bottom.Visibility(position == L"NoBottomBorderLine" ? Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
            bottom.Margin({ position == L"RightOfSelectedTab" ? 2.0 : 0.0, 0, position == L"LeftOfSelectedTab" ? 2.0 : 0.0, 0 });
        }
        if (auto drag = dragVisual.get())
        {
            drag.Visibility(dragging ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            if (auto path = backgroundPath.get()) path.Opacity(dragging ? 0.0 : 1.0);
        }
        if (applied && visual.get())
        {
            Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(), state, false);
            Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(),
                dragging ? L"DragDropVisualVisible" : L"DragDropVisualNotVisible", false);
        }
        update_state(false);
    }

    void TabViewItem::update_state(bool transitions)
    {
        ListViewItem::update_state(transitions);
        auto parent = view.get();
        bool compact = parent && parent.TabWidthMode() == TabViewWidthMode::Compact && !IsSelected();
        bool close = IsClosable() && (!parent || parent.CloseButtonOverlayMode() != TabViewCloseButtonOverlayMode::OnPointerOver ||
            IsSelected() || pointer_over());
        bool icon = !!TabViewTemplateSettings().IconElement();
        if (!applied || !visual.get()) return;
        bool local = ReadLocalValue(ForegroundProperty()) != mux::runtime::unset_value();
        auto state = [&](wchar_t const* name)
        {
            Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(), name, transitions);
        };
        if (!Template())
        {
            state(IsEnabled() ? L"Enabled" : L"Disabled");
            if (IsSelected()) state(is_pressed() ? L"PressedSelected" : pointer_over() ? L"PointerOverSelected" : L"Selected");
            else state(is_pressed() ? L"Pressed" : pointer_over() ? L"PointerOver" : L"Normal");

            hstring suffix{ !IsEnabled() ? L"Disabled" : IsSelected() ? L"Selected" :
                is_pressed() ? L"Pressed" : pointer_over() ? L"PointerOver" : L"" };
            auto foreground = [&](hstring const& key)
            {
                if (!suffix.empty() || !local)
                    if (auto value = resource(key + suffix))
                        if (auto color = value->try_as<Media::Brush>()) return color;
                return Foreground();
            };
            if (auto button = closeButton.get()) button.Visibility(close ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            if (auto header = headerHost.get())
            {
                header.Visibility(compact ? Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
                header.Foreground(foreground(L"TabViewItemHeaderForeground"));
            }
            if (auto host = iconHost.get())
            {
                host.Visibility(icon ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
                host.Margin({ 0, 0, compact ? 0.0 : 8.0, 0 });
                host.Foreground(foreground(L"TabViewItemIconForeground"));
            }
            if (auto path = backgroundPath.get())
                path.Visibility(IsSelected() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            if (auto panel = tabContainer.get())
            {
                Media::Brush brush{ nullptr };
                if (!IsSelected() && !suffix.empty())
                    if (auto value = resource(L"TabViewItemHeaderBackground" + suffix))
                        brush = value->try_as<Media::Brush>();
                if (brush) panel.Background(brush);
                else panel.ClearValue(Controls::Panel::BackgroundProperty());
            }
        }
        state(icon ? L"Icon" : L"NoIcon");
        state(compact ? L"Compact" : L"StandardWidth");
        state(close ? L"CloseButtonVisible" : L"CloseButtonCollapsed");
        if (!IsSelected() && !pointer_over())
            state(local ? L"ForegroundSet" : L"ForegroundNotSet");
    }

    void TabViewItem::replaced(Property const& key, Object const& old, Object const& value)
    {
        ListViewItem::replaced(key, old, value);
        if (&key == &IsSelectedDescriptor)
        {
            Controls::Canvas::SetZIndex(self(), IsSelected() ? 20 : 0);
            if (IsSelected())
            {
                if (auto automation = peer.get())
                    automation.RaiseAutomationEvent(Automation::Peers::AutomationEvents::SelectionItemPatternOnElementSelected);
                if (IsLoaded()) StartBringIntoView();
            }
            update_state(true);
        }
        else if (&key == &HeaderDescriptor || &key == &HeaderTemplateDescriptor) refresh_header();
        else if (&key == &IconSourceDescriptor)
        {
            auto icon = IconSource();
            TabViewTemplateSettings().IconElement(icon ? icon.CreateIconElement() : nullptr);
            refresh_header();
            update_state(false);
        }
        else if (&key == &IsClosableDescriptor || &key == &ForegroundDescriptor) update_state(false);
        else if (&key == &ContentDescriptor || &key == &ContentTemplateDescriptor || &key == &ContentTemplateSelectorDescriptor)
            if (auto owner = view.get(); owner && IsSelected()) get_self<TabView>(owner)->update_content();
    }

    TabViewItem::Size TabViewItem::ArrangeOverride(Size const& size)
    {
        auto result = ListViewItem::ArrangeOverride(size);
        if (lastSize != size)
        {
            lastSize = size;
            geometry(size);
        }
        if (auto path = backgroundPath.get())
        {
            auto y = path.ActualOffset().y;
            if (auto gap = std::round(y) - y; gap > 0)
            {
                Media::TranslateTransform translation;
                translation.Y(gap);
                path.RenderTransform(translation);
            }
            else if (path.RenderTransform()) path.RenderTransform(nullptr);
        }
        return result;
    }

    void TabViewItem::geometry(Size size)
    {
        auto height = size.Height;
        auto popupRadius = Xaml::CornerRadius{ 8, 8, 8, 8 };
        if (auto value = resource(L"OverlayCornerRadius")) popupRadius = unbox_value_or<Xaml::CornerRadius>(*value, popupRadius);
        auto const leftCorner = popupRadius.TopLeft;
        auto const rightCorner = popupRadius.TopRight;

        // The geometry of this path markup:
        //   F1 M0,h  a 4,4 0 0 0 4,-4  L 4,lc  a lc,lc 0 0 1 lc,-lc  l w,0  a rc,rc 0 0 1 rc,rc  l 0,h2  a 4,4 0 0 0 4,4 Z
        // with w = width - (lc + rc) and h2 = height - (4 + rc). Relative points are made absolute in single precision,
        // as the markup parser does. Assumes 4px curving-out corners at the bottom.
        const float lc = static_cast<float>(leftCorner);
        const float rc = static_cast<float>(rightCorner);
        const float w = static_cast<float>(size.Width - (leftCorner + rightCorner));
        const float h2 = static_cast<float>(height - (4.0f + rightCorner));

        winrt::Windows::Foundation::Point current{ 0.0f, static_cast<float>(height) };
        Media::PathFigure figure;
        figure.StartPoint(current);
        figure.IsClosed(true);
        const auto segments = figure.Segments();

        const auto addArc = [&segments, &current](float dx, float dy, float radius, Media::SweepDirection sweepDirection)
        {
            current = { current.X + dx, current.Y + dy };
            Media::ArcSegment arc;
            arc.Point(current);
            arc.Size({ radius, radius });
            arc.SweepDirection(sweepDirection);
            segments.Append(arc);
        };
        const auto addLine = [&segments, &current](winrt::Windows::Foundation::Point point)
        {
            current = point;
            Media::LineSegment line;
            line.Point(point);
            segments.Append(line);
        };

        addArc(4.0f, -4.0f, 4.0f, Media::SweepDirection::Counterclockwise);
        addLine({ 4.0f, lc });
        addArc(lc, -lc, lc, Media::SweepDirection::Clockwise);
        addLine({ current.X + w, current.Y });
        addArc(rc, rc, rc, Media::SweepDirection::Clockwise);
        addLine({ current.X, current.Y + h2 });
        addArc(4.0f, 4.0f, 4.0f, Media::SweepDirection::Counterclockwise);

        Media::PathGeometry geometry;
        geometry.FillRule(Media::FillRule::Nonzero);
        geometry.Figures().Append(figure);
        TabViewTemplateSettings().TabGeometry(geometry);
        if (!Template())
            if (auto path = backgroundPath.get().try_as<Shapes::Path>()) path.Data(geometry);
    }

    void TabViewItem::raise_close(CloseArgs const& args)
    {
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Tab, CloseArgs>;
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.TabViewItem.CloseRequested", self().as<Tab>(), args);
    }

    void TabViewItem::request_close()
    {
        if (auto owner = view.get(); owner && IsClosable()) get_self<TabView>(owner)->close(self().as<Tab>(), true);
    }

    void TabViewItem::pointer_state()
    {
        update_state(true);
        if (auto owner = view.get()) get_self<TabView>(owner)->update_states();
    }

    void TabViewItem::OnPointerPressed(Input::PointerRoutedEventArgs const& args)
    {
        auto properties = args.GetCurrentPoint(self()).Properties();
        if (properties.IsMiddleButtonPressed() && CapturePointer(args.Pointer()))
        {
            middlePointer = args.Pointer().PointerId();
            middlePressed = true;
            args.Handled(true);
            return;
        }
        if (properties.IsLeftButtonPressed() && (GetKeyState(VK_CONTROL) & 0x8000))
        {
            IsSelected(true);
            return;
        }
        ListViewItem::OnPointerPressed(args);
    }

    void TabViewItem::OnPointerReleased(Input::PointerRoutedEventArgs const& args)
    {
        if (middlePointer && middlePointer == args.Pointer().PointerId() &&
            !args.GetCurrentPoint(self()).Properties().IsMiddleButtonPressed())
        {
            bool close = std::exchange(middlePressed, false);
            middlePointer = 0;
            ReleasePointerCapture(args.Pointer());
            args.Handled(true);
            if (close) request_close();
            return;
        }
        ListViewItem::OnPointerReleased(args);
    }

    void TabViewItem::OnPointerCaptureLost(Input::PointerRoutedEventArgs const& args)
    {
        middlePointer = 0;
        middlePressed = false;
        ListViewItem::OnPointerCaptureLost(args);
        pointer_state();
    }

    void TabViewItem::OnPointerCanceled(Input::PointerRoutedEventArgs const& args)
    {
        if (middlePointer) ReleasePointerCapture(args.Pointer());
        OnPointerCaptureLost(args);
    }

    void TabViewItem::OnPointerEntered(Input::PointerRoutedEventArgs const& args)
    {
        ListViewItem::OnPointerEntered(args);
        if (middlePointer) middlePressed = true;
        pointer_state();
    }

    void TabViewItem::OnPointerExited(Input::PointerRoutedEventArgs const& args)
    {
        ListViewItem::OnPointerExited(args);
        middlePressed = false;
        pointer_state();
    }

    void TabViewItem::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using mux::runtime::Key;
        auto key = args.Key();
        if (auto owner = view.get(); owner && !args.Handled() && (key == Key::Left || key == Key::Right))
        {
            auto parent = get_self<TabView>(owner);
            bool forward = (key == Key::Right) != (FlowDirection() == Xaml::FlowDirection::RightToLeft);
            if ((GetKeyState(VK_MENU) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000))
            {
                if (owner.CanReorderTabs()) { parent->reorder(self().as<Tab>(), forward); args.Handled(true); }
            }
            else args.Handled(parent->move_focus(forward));
        }
        if (!args.Handled()) ListViewItem::OnKeyDown(args);
    }

    bool TabViewItem::DefaultIsClosable() { return true; }
}
