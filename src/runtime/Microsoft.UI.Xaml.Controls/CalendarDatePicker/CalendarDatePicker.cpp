// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CalendarDatePicker/CalendarDatePicker.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CalendarDatePicker/CalendarDatePickerDateChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CalendarView/CalendarView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DatePicker/PickerCalendar.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/CalendarDatePickerAutomationPeer/CalendarDatePickerAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandResources.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    CalendarDatePicker::Value CalendarDatePicker::DefaultMinDate() { return picking::default_limits().first; }
    CalendarDatePicker::Value CalendarDatePicker::DefaultMaxDate() { return picking::default_limits().second; }
    hstring CalendarDatePicker::DefaultPlaceholderText()
    {
        return mux::runtime::command_string(5105, L"select a date");
    }

    void CalendarDatePicker::SetDisplayDate(Value const& date)
    {
        tracking.check_thread();
        display = date;
        if (auto view = calendar.get()) view.SetDisplayDate(date);
    }

    void CalendarDatePicker::SetYearDecadeDisplayDimensions(int32_t columns, int32_t rows)
    {
        tracking.check_thread();
        if (columns < 1 || rows < 1 || columns > INT32_MAX / rows) throw hresult_invalid_argument();
        dimensions = std::pair{ columns, rows };
        if (auto view = calendar.get()) view.SetYearDecadeDisplayDimensions(columns, rows);
    }

    hstring CalendarDatePicker::formatted()
    {
        auto date = Date();
        if (!date) return PlaceholderText();
        auto pattern = DateFormat();
        if (pattern.empty()) return picking::Formatter::ShortDate().Format(date.Value());
        return picking::formatter(pattern, CalendarIdentifier(), Language()).Format(date.Value());
    }

    CalendarDatePicker::Visual CalendarDatePicker::default_content()
    {
        Controls::StackPanel panel, body;
        get_self<Xaml::implementation::FrameworkElement>(panel.as<Element>())->scopeRoot = true;
        layout = panel;
        Controls::ContentPresenter header, help;
        header.Name(L"HeaderContentPresenter");
        help.Name(L"DescriptionPresenter");
        Controls::Grid face;
        face.Name(L"Root");
        face.MinWidth(168);
        face.MinHeight(32);
        face.Background(Media::SolidColorBrush(winrt::Windows::UI::Color{ 0, 0, 0, 0 }));
        Controls::TextBlock text, icon;
        text.Name(L"DateText");
        text.VerticalAlignment(Xaml::VerticalAlignment::Center);
        text.Margin({ 10, 4, 36, 4 });
        icon.Text(L"\xE787");
        icon.FontFamily(Media::FontFamily(L"Segoe Fluent Icons"));
        icon.Margin({ 0, 0, 10, 0 });
        icon.VerticalAlignment(Xaml::VerticalAlignment::Center);
        icon.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        face.Children().Append(text);
        face.Children().Append(icon);
        body.Children().Append(face);
        body.Children().Append(help);
        panel.Children().Append(header);
        panel.Children().Append(body);
        return panel;
    }

    void CalendarDatePicker::OnApplyTemplate()
    {
        target = GetTemplateChild(L"Root").try_as<Controls::Grid>();
        headerPart = GetTemplateChild(L"HeaderContentPresenter").try_as<Controls::ContentPresenter>();
        description = GetTemplateChild(L"DescriptionPresenter").try_as<Controls::ContentPresenter>();
        dateLabel = GetTemplateChild(L"DateText").try_as<Controls::TextBlock>();
        connect_calendar();
        update_state(false);
        visibility();
    }

    void CalendarDatePicker::connect_calendar()
    {
        auto anchor = target.get();
        auto attached = anchor ? Popup::GetAttachedFlyout(anchor) : Popup{ nullptr };
        auto view = GetTemplateChild(L"CalendarView").try_as<Controls::CalendarView>();
        if (!attached)
        {
            attached = Controls::Flyout{};
            if (anchor) Popup::SetAttachedFlyout(anchor, attached);
        }
        if (auto flyout = attached.try_as<Controls::Flyout>())
        {
            if (!view) view = flyout.Content().try_as<Controls::CalendarView>();
            if (!view)
            {
                view = Controls::CalendarView{};
                view.Name(L"CalendarView");
            }
            if (!flyout.Content()) flyout.Content(view);
        }
        popup.set(attached);
        calendar.set(view);
        configure();
        opened = attached.Opened([weak = get_weak()](auto const&, Object const& args)
        {
            if (auto picker = weak.get())
            {
                if (!picker->IsCalendarOpen()) picker->IsCalendarOpen(true);
                picker->raise<Event>(L"Microsoft.UI.Xaml.Controls.CalendarDatePicker.Opened", picker->self(), args);
            }
        });
        closed = attached.Closed([weak = get_weak()](auto const&, Object const& args)
        {
            if (auto picker = weak.get())
            {
                picker->IsCalendarOpen(false);
                picker->raise<Event>(L"Microsoft.UI.Xaml.Controls.CalendarDatePicker.Closed", picker->self(), args);
            }
        });
        if (!view) return;
        changing = view.CalendarViewDayItemChanging([weak = get_weak()](Controls::CalendarView const& sender,
            Controls::CalendarViewDayItemChangingEventArgs const& args)
        {
            if (auto picker = weak.get())
                picker->raise<Controls::CalendarViewDayItemChangingEventHandler>(
                    L"Microsoft.UI.Xaml.Controls.CalendarDatePicker.CalendarViewDayItemChanging", sender, args);
        });
        selection = view.SelectedDatesChanged([weak = get_weak()](Controls::CalendarView const& sender,
            Controls::CalendarViewSelectedDatesChangedEventArgs const& args)
        {
            auto picker = weak.get();
            if (!picker || picker->synchronizing || sender.SelectionMode() != CalendarViewSelectionMode::Single) return;
            auto added = args.AddedDates();
            if (added.Size())
            {
                auto value = box_value(added.GetAt(0)).as<Reference>();
                picker->IsCalendarOpen(false);
                picker->Date(value);
            }
            else picker->Date(nullptr);
        });
        if (dimensions) view.SetYearDecadeDisplayDimensions(dimensions->first, dimensions->second);
        if (display) view.SetDisplayDate(*display);
    }

    void CalendarDatePicker::disconnect_calendar()
    {
        if (auto view = calendar.get())
        {
            view.CalendarViewDayItemChanging(changing);
            view.SelectedDatesChanged(selection);
        }
        if (auto flyout = popup.get())
        {
            flyout.Opened(opened);
            flyout.Closed(closed);
            if (flyout.IsOpen()) flyout.Hide();
        }
        calendar.set(nullptr);
        popup.set(nullptr);
        layout = {};
        target = {};
        dateLabel = {};
        headerPart = {};
        description = {};
    }

    void CalendarDatePicker::configure(Property const* key)
    {
        if (auto flyout = popup.get(); flyout && (!key || key == &LightDismissOverlayModeDescriptor))
            flyout.LightDismissOverlayMode(LightDismissOverlayMode());
        auto view = calendar.get();
        if (!view) return;
        if (!key || key == &CalendarViewStyleDescriptor) view.Style(CalendarViewStyle());
        if (!key || key == &LanguageDescriptor) view.Language(Language());
        if (!key || key == &FlowDirectionDescriptor) view.FlowDirection(FlowDirection());
        if (!key || key == &CalendarIdentifierDescriptor) view.CalendarIdentifier(CalendarIdentifier());
        if (!key || key == &MinDateDescriptor) view.MinDate(MinDate());
        if (!key || key == &MaxDateDescriptor) view.MaxDate(MaxDate());
        if (!key || key == &FirstDayOfWeekDescriptor) view.FirstDayOfWeek(FirstDayOfWeek());
        if (!key || key == &DayOfWeekFormatDescriptor) view.DayOfWeekFormat(DayOfWeekFormat());
        if (!key || key == &IsGroupLabelVisibleDescriptor) view.IsGroupLabelVisible(IsGroupLabelVisible());
        if (!key || key == &IsOutOfScopeEnabledDescriptor) view.IsOutOfScopeEnabled(IsOutOfScopeEnabled());
        if (!key || key == &IsTodayHighlightedDescriptor) view.IsTodayHighlighted(IsTodayHighlighted());
        if (!key || key == &DisplayModeDescriptor) view.DisplayMode(DisplayMode());
    }

    void CalendarDatePicker::visibility()
    {
        auto flyout = popup.get();
        if (!flyout) return;
        if (IsCalendarOpen())
        {
            if (!host() || !IsEnabled()) return;
            auto anchor = target.get();
            if (!flyout.IsOpen()) flyout.ShowAt(anchor ? anchor.as<Element>() : element());
            sync();
        }
        else if (flyout.IsOpen())
        {
            flyout.Hide();
            if (flyout.IsOpen()) IsCalendarOpen(true);
        }
    }

    void CalendarDatePicker::sync()
    {
        auto view = calendar.get();
        if (!view || !IsCalendarOpen() || synchronizing) return;
        synchronizing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ synchronizing };
        auto selected = Date();
        if (!selected) view.SelectedDates().Clear();
        else
        {
            auto date = selected.Value();
            view.SetDisplayDate(date);
            auto item = get_self<CalendarView>(view)->day_item(date);
            if ((item && item.IsBlackout()) || view.SelectionMode() == CalendarViewSelectionMode::None)
                view.SelectedDates().Clear();
            else view.SelectedDates().ReplaceAll({ date });
        }
    }

    void CalendarDatePicker::loaded(bool live, bool deferred)
    {
        if (!live && popup.get() && popup.get().IsOpen()) IsCalendarOpen(false);
        Control::loaded(live, deferred);
        if (live && applied && IsCalendarOpen()) visibility();
    }

    void CalendarDatePicker::replacing(Property const& key, Object const& old, Object const& next)
    {
        Control::replacing(key, old, next);
        if (&key == &CalendarIdentifierDescriptor) picking::calendar(unbox_value<hstring>(next));
        if (&key == &DateFormatDescriptor || &key == &DayOfWeekFormatDescriptor)
        {
            auto pattern = unbox_value<hstring>(next);
            if (!pattern.empty()) picking::formatter(pattern, CalendarIdentifier(), Language());
        }
    }

    void CalendarDatePicker::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) disconnect_calendar();
        Control::replaced(key, old, next);
        if (&key == &IsCalendarOpenDescriptor) visibility();
        if (&key == &IsEnabledDescriptor)
        {
            if (!IsEnabled()) IsCalendarOpen(false);
            else if (IsCalendarOpen()) visibility();
        }
        if (applied) configure(&key);
        if (&key == &DateDescriptor || &key == &MinDateDescriptor || &key == &MaxDateDescriptor)
        {
            auto date = Date();
            if (date && MinDate() <= MaxDate())
            {
                auto clamped = std::clamp(date.Value(), MinDate(), MaxDate());
                if (date.Value() != clamped)
                {
                    Date(box_value(clamped).as<Reference>());
                    return;
                }
            }
            if (&key == &DateDescriptor)
            {
                auto previous = old.try_as<Reference>();
                if (previous && date && previous.Value() == date.Value()) return;
                sync();
                using Args = Controls::CalendarDatePickerDateChangedEventArgs;
                raise<winrt::Windows::Foundation::TypedEventHandler<Controls::CalendarDatePicker, Args>>(
                    L"Microsoft.UI.Xaml.Controls.CalendarDatePicker.DateChanged", self().as<Controls::CalendarDatePicker>(),
                    make<CalendarDatePickerDateChangedEventArgs>(previous, date));
            }
        }
        if (applied && (key.owner == L"Microsoft.UI.Xaml.Controls.CalendarDatePicker" ||
            &key == &LanguageDescriptor || &key == &IsEnabledDescriptor)) update_state(true);
    }

    void CalendarDatePicker::update_state(bool transitions)
    {
        auto control = self().as<Controls::Control>();
        auto state = [&](hstring const& name) { Xaml::VisualStateManager::GoToState(control, name, transitions); };
        state(!IsEnabled() ? L"Disabled" : pressed ? L"Pressed" : over ? L"PointerOver" : L"Normal");
        state(FocusState() == Xaml::FocusState::Unfocused ? L"Unfocused" :
            FocusState() == Xaml::FocusState::Pointer ? L"PointerFocused" : L"Focused");
        state(Date() ? L"Selected" : L"Unselected");
#ifdef MUX_PRERELEASE
        bool left = HeaderPlacement() == Controls::ControlHeaderPlacement::Left;
        if (auto panel = layout.get()) panel.Orientation(left ? Controls::Orientation::Horizontal : Controls::Orientation::Vertical);
        state(left ? L"LeftHeader" : L"TopHeader");
#endif
        if (auto header = headerPart.get())
        {
            header.ContentTemplate(HeaderTemplate());
            header.Content(Header());
            header.Visibility(Header() || HeaderTemplate() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        if (auto help = description.get())
        {
            help.Content(Description());
            help.Visibility(Description() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        if (auto label = dateLabel.get())
        {
            auto text = formatted();
            auto previous = label.Text();
            label.Text(text);
            if (layout.get()) label.Opacity(Date() ? 1 : 0.65);
            if (auto current = peer.get(); current && previous != text)
                current.RaisePropertyChangedEvent(Automation::ValuePatternIdentifiers::ValueProperty(),
                    box_value(previous), box_value(text));
        }
    }

    bool CalendarDatePicker::inside(Object const& source)
    {
        auto anchor = target.get();
        if (!anchor) return true;
        for (auto item = source.try_as<Visual>(); item && item != self(); item = node(item).visual_parent())
            if (item == anchor) return true;
        return false;
    }

    void CalendarDatePicker::OnTapped(Input::TappedRoutedEventArgs const& args)
    {
        if (!IsEnabled() || !inside(args.OriginalSource())) return;
        Focus(Xaml::FocusState::Pointer);
        IsCalendarOpen(true);
        if (IsCalendarOpen()) Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Invoke, self());
        args.Handled(true);
    }

    void CalendarDatePicker::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using mux::runtime::Key;
        if (!IsEnabled() || args.KeyStatus().IsMenuKeyDown || ((GetKeyState(VK_CONTROL) | GetKeyState(VK_SHIFT)) & 0x8000)) return;
        if (args.Key() == Key::Enter || args.Key() == Key::Space)
        {
            IsCalendarOpen(true);
            if (IsCalendarOpen()) Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Invoke, self());
        }
        else if (args.Key() == Key::Escape && IsCalendarOpen()) IsCalendarOpen(false);
        else return;
        args.Handled(true);
    }

    void CalendarDatePicker::OnPointerEntered(Input::PointerRoutedEventArgs const& args)
    {
        over = inside(args.OriginalSource());
        update_state(true);
    }

    void CalendarDatePicker::OnPointerPressed(Input::PointerRoutedEventArgs const& args)
    {
        pressed = IsEnabled() && inside(args.OriginalSource());
        update_state(true);
    }

    void CalendarDatePicker::OnPointerReleased(Input::PointerRoutedEventArgs const&) { pressed = false; update_state(true); }
    void CalendarDatePicker::OnPointerCanceled(Input::PointerRoutedEventArgs const&) { pressed = false; update_state(true); }
    void CalendarDatePicker::OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) { pressed = false; update_state(true); }
    void CalendarDatePicker::OnPointerExited(Input::PointerRoutedEventArgs const&) { over = pressed = false; update_state(true); }
    void CalendarDatePicker::OnGotFocus(Xaml::RoutedEventArgs const&) { update_state(true); }
    void CalendarDatePicker::OnLostFocus(Xaml::RoutedEventArgs const&) { update_state(true); }

    CalendarDatePicker::Peer CalendarDatePicker::OnCreateAutomationPeer()
    {
        return Automation::Peers::CalendarDatePickerAutomationPeer(self().as<Controls::CalendarDatePicker>());
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    hstring CalendarDatePickerAutomationPeer::GetLocalizedControlTypeCore()
    {
        return mux::runtime::command_string(5522, L"calendar date picker");
    }

    AutomationPeer::Object CalendarDatePickerAutomationPeer::GetPatternCore(Pattern const& kind)
    {
        if (kind == Pattern::Invoke) return get_strong().as<Automation::Provider::IInvokeProvider>();
        if (kind == Pattern::Value) return get_strong().as<Automation::Provider::IValueProvider>();
        return FrameworkElementAutomationPeer::GetPatternCore(kind);
    }

    void CalendarDatePickerAutomationPeer::Invoke()
    {
        if (!IsEnabled()) throw hresult_error(HRESULT(0x80040200));
        Owner().as<Controls::CalendarDatePicker>().IsCalendarOpen(true);
    }

    hstring CalendarDatePickerAutomationPeer::Value()
    {
        auto picker = Owner().as<Controls::CalendarDatePicker>();
        return get_self<Controls::implementation::CalendarDatePicker>(picker)->formatted();
    }

    void CalendarDatePickerAutomationPeer::SetValue(hstring const&)
    {
        // Preserve the read-only CalendarDatePicker provider's HRESULT. Date changes
        // go through the calendar's selection provider, never through a text setter.
        throw hresult_error(E_NOTIMPL, L"CalendarDatePicker exposes a read-only automation value.");
    }
}
