// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_CALENDARVIEWPEERS)
    CalendarViewDayItem::Peer CalendarViewDayItem::OnCreateAutomationPeer()
    {
        return make_self<Automation::Peers::implementation::CalendarViewDayItemAutomationPeer>(self().as<Controls::CalendarViewDayItem>()).as<Peer>();
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/CalendarView/CalendarView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/CalendarView/CalendarViewDayItem.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void CalendarViewDayItem::SetDensityColors(Colors const& colors)
    {
        tracking.check_thread();
        std::vector<Color> next;
        if (colors)
        {
            for (auto color : colors)
            {
                next.push_back(color);
                if (next.size() == 10) break;
            }
        }
        density = std::move(next);
        InvalidateArrange();
    }

    void CalendarViewDayItem::prepare_day(Controls::CalendarView const& owner,
        winrt::Windows::Foundation::DateTime date, hstring const& day, hstring const& group)
    {
        calendar = owner;
        text = day;
        label = group;
        update(DateDescriptor, Source::Local, box_value(date));
        refresh();
    }

    CalendarViewDayItem::Visual CalendarViewDayItem::default_content()
    {
        Controls::Grid face;
        Controls::TextBlock value, group;
        value.IsHitTestVisible(false);
        group.IsHitTestVisible(false);
        number = value;
        caption = group;
        face.Children().Append(value);
        face.Children().Append(group);
        refresh();
        return face;
    }

    void CalendarViewDayItem::refresh()
    {
        auto view = calendar.get();
        if (!view) return;
        auto value = number.get(), group = caption.get();
        if (value && group)
        {
            bool disabled = !IsEnabled() || !view.IsEnabled();
            auto brush = view.CalendarItemForeground();
            if (disabled) brush = selected ? view.SelectedDisabledForeground() : view.DisabledForeground();
            else if (IsBlackout()) brush = today ? view.TodayBlackoutForeground() : view.BlackoutForeground();
            else if (today) brush = view.TodayForeground();
            else if (selected) brush = pressed ? view.SelectedPressedForeground() :
                over ? view.SelectedHoverForeground() : view.SelectedForeground();
            else if (outside) brush = pressed ? view.OutOfScopePressedForeground() :
                over ? view.OutOfScopeHoverForeground() : view.OutOfScopeForeground();
            else if (pressed) brush = view.PressedForeground();
            if (!brush) brush = view.CalendarItemForeground();
            if (!brush) brush = Foreground();
            if (!brush && today) brush = Media::SolidColorBrush(Color{ 255, 255, 255, 255 });
            value.Foreground(brush);
            group.Foreground(brush);
            value.Opacity(disabled || outside || IsBlackout() ? 0.55 : 1.0);
            value.Text(text);
            value.Margin(view.DayItemMargin());
            value.FontFamily(view.DayItemFontFamily() ? view.DayItemFontFamily() : FontFamily());
            value.FontSize(view.DayItemFontSize());
            value.FontStyle(view.DayItemFontStyle());
            value.FontWeight(today ? view.TodayFontWeight() : view.DayItemFontWeight());
            value.HorizontalAlignment(view.HorizontalDayItemAlignment());
            value.VerticalAlignment(view.VerticalDayItemAlignment());
            group.Text(label);
            group.Visibility(label.empty() ? Xaml::Visibility::Collapsed : Xaml::Visibility::Visible);
            group.Margin(view.FirstOfMonthLabelMargin());
            group.FontFamily(view.FirstOfMonthLabelFontFamily() ? view.FirstOfMonthLabelFontFamily() : FontFamily());
            group.FontSize(view.FirstOfMonthLabelFontSize());
            group.FontStyle(view.FirstOfMonthLabelFontStyle());
            group.FontWeight(view.FirstOfMonthLabelFontWeight());
            group.HorizontalAlignment(view.HorizontalFirstOfMonthLabelAlignment());
            group.VerticalAlignment(view.VerticalFirstOfMonthLabelAlignment());
        }
        update_state(true);
        InvalidateArrange();
    }

    void CalendarViewDayItem::update_state(bool transitions)
    {
        if (!applied) return;
        auto item = self().as<Controls::Control>();
        Xaml::VisualStateManager::GoToState(item, !IsEnabled() ? L"Disabled" :
            pressed ? L"Pressed" : over ? L"PointerOver" : L"Normal", transitions);
        Xaml::VisualStateManager::GoToState(item, selected ? L"Selected" : L"Unselected", transitions);
        Xaml::VisualStateManager::GoToState(item, keyboard ? L"Focused" : L"Unfocused", transitions);
    }

    void CalendarViewDayItem::paint(Surface& surface, Rect const& bounds, double opacity)
    {
        auto view = calendar.get();
        if (!view)
        {
            Control::paint(surface, bounds, opacity);
            return;
        }
        bool disabled = !IsEnabled() || !view.IsEnabled();
        auto fill = Background();
        if (!fill)
        {
            if (today)
            {
                fill = disabled ? view.TodayDisabledBackground() : IsBlackout() ? view.TodayBlackoutBackground() :
                    pressed ? view.TodayPressedBackground() : over ? view.TodayHoverBackground() : view.TodayBackground();
                if (!fill) fill = view.TodayBackground();
                if (!fill) fill = Media::SolidColorBrush(Color{ 255, 0, 103, 192 });
            }
            else if (disabled) fill = view.CalendarItemDisabledBackground();
            else if (IsBlackout()) fill = view.BlackoutBackground();
            else if (pressed) fill = view.CalendarItemPressedBackground();
            else if (over) fill = view.CalendarItemHoverBackground();
            else if (outside) fill = view.OutOfScopeBackground();
            if (!fill) fill = view.CalendarItemBackground();
            if (!fill && (pressed || over)) fill = Media::SolidColorBrush(Color{ uint8_t(pressed ? 48 : 24), 90, 90, 90 });
        }
        auto outline = view.CalendarItemBorderBrush();
        if (selected)
        {
            outline = disabled ? view.SelectedDisabledBorderBrush() : pressed ? view.SelectedPressedBorderBrush() :
                over ? view.SelectedHoverBorderBrush() : view.SelectedBorderBrush();
            if (!outline) outline = view.SelectedBorderBrush();
            if (!outline) outline = Media::SolidColorBrush(Color{ 255, 0, 103, 192 });
        }
        else if (pressed) outline = view.PressedBorderBrush();
        else if (over) outline = view.HoverBorderBrush();
        if (keyboard && view.FocusBorderBrush()) outline = view.FocusBorderBrush();
        auto corners = view.CalendarItemCornerRadius();
        surface.box(bounds, fill, outline, view.CalendarItemBorderThickness(), opacity, corners, BackgroundSizing());
        if (today && selected)
        {
            auto inner = view.TodaySelectedInnerBorderBrush();
            if (!inner) inner = Media::SolidColorBrush(Color{ 255, 255, 255, 255 });
            surface.box({ bounds.X + 2, bounds.Y + 2, std::max(0.f, bounds.Width - 4), std::max(0.f, bounds.Height - 4) },
                nullptr, inner, { 1, 1, 1, 1 }, opacity, corners, BackgroundSizing());
        }
        float step = std::max(0.f, bounds.Height - 4) / 10;
        float top = bounds.Y + bounds.Height - 2;
        for (auto color : density)
        {
            top -= step;
            surface.fill({ bounds.X + 3, top, std::max(0.f, bounds.Width - 6), step * 0.8f },
                Media::SolidColorBrush(color), opacity * (outside ? 0.35 : 0.6));
        }
        if (IsBlackout())
        {
            auto strike = view.BlackoutStrikethroughBrush();
            if (!strike) strike = Media::SolidColorBrush(Color{ 180, 96, 96, 96 });
            surface.fill({ bounds.X + 6, bounds.Y + bounds.Height * 0.5f, std::max(0.f, bounds.Width - 12), 1 }, strike, opacity);
        }
    }

    void CalendarViewDayItem::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &IsBlackoutDescriptor && IsBlackout())
            if (auto view = calendar.get()) get_self<CalendarView>(view)->blackout(Date());
        if (&key == &IsBlackoutDescriptor || &key == &IsEnabledDescriptor || &key == &ForegroundDescriptor) refresh();
    }

    void CalendarViewDayItem::OnTapped(Input::TappedRoutedEventArgs const& args)
    {
        if (auto view = calendar.get(); view && IsEnabled())
        {
            Focus(Xaml::FocusState::Pointer);
            get_self<CalendarView>(view)->activate(Date(), Xaml::FocusState::Pointer);
            args.Handled(true);
        }
    }

    void CalendarViewDayItem::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using mux::runtime::Key;
        if (args.Key() != Key::Space && args.Key() != Key::Enter) return;
        if (auto view = calendar.get(); view && IsEnabled())
        {
            get_self<CalendarView>(view)->activate(Date(), Xaml::FocusState::Keyboard);
            args.Handled(true);
        }
    }

    void CalendarViewDayItem::OnGotFocus(Xaml::RoutedEventArgs const&)
    {
        keyboard = FocusState() == Xaml::FocusState::Keyboard;
        if (auto view = calendar.get()) get_self<CalendarView>(view)->on_focus(Date());
        refresh();
    }

    void CalendarViewDayItem::OnLostFocus(Xaml::RoutedEventArgs const&) { keyboard = false; refresh(); }
    void CalendarViewDayItem::OnPointerEntered(Input::PointerRoutedEventArgs const&) { over = true; refresh(); }
    void CalendarViewDayItem::OnPointerExited(Input::PointerRoutedEventArgs const&) { over = pressed = false; refresh(); }
    void CalendarViewDayItem::OnPointerPressed(Input::PointerRoutedEventArgs const&) { pressed = true; refresh(); }
    void CalendarViewDayItem::OnPointerReleased(Input::PointerRoutedEventArgs const&) { pressed = false; refresh(); }
    void CalendarViewDayItem::OnPointerCanceled(Input::PointerRoutedEventArgs const&) { pressed = over = false; refresh(); }
}
#endif
