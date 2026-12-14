// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Phone/Phone.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TimePicker/TimePicker.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TimePickerFlyout/TimePickerFlyout.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DatePicker/PickerCalendar.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TimePicker/TimePickerValueChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TimePicker/TimePickerSelectedValueChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/TimePickerAutomationPeer/TimePickerAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandResources.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    static constexpr picking::Names timeFields{ L"Hour", L"Minute", L"Period" };

    hstring TimePicker::DefaultClockIdentifier() { return picking::Formatter(L"hour").Clock(); }

    TimePicker::Peer TimePicker::OnCreateAutomationPeer()
    {
        return Automation::Peers::TimePickerAutomationPeer(self().as<Controls::TimePicker>());
    }

    TimePicker::Visual TimePicker::default_content() { return parts.build(timeFields); }

    void TimePicker::OnApplyTemplate()
    {
        parts.attach(self().as<Controls::Control>(), timeFields,
            [weak = get_weak()] { if (auto owner = weak.get()) owner->show(); },
            [weak = get_weak()](int field, int index)
            {
                if (auto owner = weak.get(); owner && !owner->parts.updating() && index >= 0) owner->select(field, index);
            });
        refresh();
    }

    void TimePicker::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (parts.shortcut(args) && IsEnabled())
        {
            args.Handled(true);
            show();
        }
    }

    void TimePicker::update_state(bool transitions)
    {
        picking::header(parts, *this, transitions);
        Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(), SelectedTime() ? L"HasTime" : L"HasNoTime", transitions);
    }

    void TimePicker::replacing(Property const& key, Object const& old, Object const& next)
    {
        Control::replacing(key, old, next);
        if (&key == &ClockIdentifierDescriptor) picking::Calendar{}.ChangeClock(unbox_value<hstring>(next));
        else if (&key == &MinuteIncrementDescriptor)
        {
            int step = unbox_value<int32_t>(next);
            if (step < 0 || step > 59) throw hresult_invalid_argument();
        }
        else if (&key == &TimeDescriptor || (&key == &SelectedTimeDescriptor && next))
            picking::normalize(unbox_value<Value>(next), MinuteIncrement());
    }

    void TimePicker::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            cancel_selection();
            parts.detach();
        }
        Control::replaced(key, old, next);
        if (&key == &SelectedTimeDescriptor)
        {
            auto current = SelectedTime();
            auto value = current ? current.Value() : DefaultTime();
            if (value != Time()) Time(value);
            else if (current && value == DefaultTime()) SelectedTime(nullptr);
            return;
        }
        if (&key == &TimeDescriptor || &key == &MinuteIncrementDescriptor)
        {
            auto value = picking::normalize(Time(), MinuteIncrement());
            if (value != Time())
            {
                Time(value);
                return;
            }
            if (&key == &TimeDescriptor)
            {
                auto previous = unbox_value<Value>(old);
                auto selected = SelectedTime();
                auto current = picking::nullable(value, DefaultTime());
                if (!!selected != !!current || (selected && selected.Value() != value)) SelectedTime(current);
                if (applied) refresh();
                auto sender = self().as<Controls::TimePicker>();
                raise<winrt::Windows::Foundation::EventHandler<Controls::TimePickerValueChangedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.TimePicker.TimeChanged", sender, make<TimePickerValueChangedEventArgs>(previous, value));
                raise<winrt::Windows::Foundation::TypedEventHandler<Controls::TimePicker, Controls::TimePickerSelectedValueChangedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.TimePicker.SelectedTimeChanged", sender,
                    make<TimePickerSelectedValueChangedEventArgs>(picking::nullable(previous, DefaultTime()), current));
                return;
            }
        }
        if (applied && (key.owner == L"Microsoft.UI.Xaml.Controls.TimePicker" || &key == &LanguageDescriptor ||
            &key == &IsEnabledDescriptor)) refresh();
    }

    void TimePicker::refresh()
    {
        using namespace std::chrono;
        auto clockId = ClockIdentifier();
        bool twelve = clockId == L"12HourClock";
        auto selected = SelectedTime();
        int increment = MinuteIncrement() ? MinuteIncrement() : 60;
        auto time = picking::normalize(selected ? selected.Value() : TimePickerFlyout::DefaultTime(), MinuteIncrement());
        int total = int(duration_cast<minutes>(time).count());
        auto language = Language();
        auto format = [&](hstring const& pattern)
        {
            return picking::formatter(pattern, L"GregorianCalendar", language, clockId);
        };
        auto order = format(L"hour minute").Patterns().GetAt(0);
        auto value = picking::calendar(L"GregorianCalendar");
        // Use a fixed date for the hour and period strings so that the
        // spring transition on the current date cannot skip a displayed hour.
        value.Year(2012);
        value.Day(1);
        value.Month(1);
        value.Hour(total / 60);
        value.Minute(total % 60);
        auto date = value.GetDateTime();
        picking::Labels labels{ mux::runtime::command_string(5577, L"hour"),
            mux::runtime::command_string(5578, L"minute"), mux::runtime::command_string(5579, L"AM") };
        std::array patterns{ L"{hour.integer(1)}", L"{minute.integer(2)}", L"{period.abbreviated(2)}" };
        std::array counts{ twelve ? 12 : 24, 1 + 59 / increment, 2 };
        std::array indices{ total / 60 % counts[0], total % 60 / increment, total / 720 };
        for (int field = 0; field < (twelve ? 3 : 2); ++field)
        {
            auto part = format(patterns[field]);
            if (selected) labels[field] = part.Format(date);
            if (!parts.has_selector(field)) continue;
            picking::Parts::Values items;
            for (int i = 0; i < counts[field]; ++i)
            {
                if (field == 1) value.Minute(i * increment);
                else value.Hour(field == 2 ? i * 12 : i);
                items.push_back(box_value(part.Format(value.GetDateTime())));
            }
            parts.options(field, std::move(items), indices[field]);
        }
        parts.display(order, { L"{hour", L"{minute", L"{period" }, labels, { true, true, twelve },
            Controls::Orientation::Horizontal, !!selected);
        if (auto button = parts.button.get()) button.IsEnabled(IsEnabled());
        update_state(true);
    }

    void TimePicker::select(int field, int index)
    {
        using namespace std::chrono;
        auto current = SelectedTime();
        auto time = current ? current.Value() : picking::normalize(TimePickerFlyout::DefaultTime(), MinuteIncrement());
        int total = int(duration_cast<minutes>(time).count());
        if (field == 0)
            total = (ClockIdentifier() == L"12HourClock" ? total / 720 * 720 : 0) + index * 60 + total % 60;
        else if (field == 1) total = total / 60 * 60 + index * MinuteIncrement();
        else total = total % 720 + index * 720;
        SelectedTime(picking::nullable(Value{ minutes(total) }, DefaultTime()));
    }

    void TimePicker::loaded(bool live, bool deferred)
    {
        if (!live) cancel_selection();
        Control::loaded(live, deferred);
    }

    void TimePicker::cancel_selection()
    {
        if (auto operation = selection.get())
        {
            selection.set(nullptr);
            operation.Cancel();
        }
    }

    void TimePicker::show()
    {
        auto target = parts.button.get();
        if (!target || !IsEnabled() || selection.get()) return;
        auto operation = mux::runtime::phone::XamlControlsGetTimePickerSelection(self().as<Controls::TimePicker>(), target);
        if (!operation) return;
        selection.set(operation);
        operation.Completed([weak = get_weak()](auto const& sender, winrt::Windows::Foundation::AsyncStatus status)
        {
            auto owner = weak.get();
            if (!owner || owner->selection.get() != sender) return;
            owner->selection.set(nullptr);
            if (status == winrt::Windows::Foundation::AsyncStatus::Completed)
                if (auto result = sender.GetResults()) owner->SelectedTime(result);
        });
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    hstring TimePickerAutomationPeer::GetNameCore()
    {
        if (auto name = FrameworkElementAutomationPeer::GetNameCore(); !name.empty()) return name;
        if (auto picker = Owner().try_as<Controls::TimePicker>())
            if (auto header = picker.Header()) return mux::runtime::item_text(header);
        return mux::runtime::command_string(5272, L"time picker");
    }
}
