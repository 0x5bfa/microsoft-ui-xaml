// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Phone/Phone.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/DatePicker.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/PickerCalendar.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/DatePickerValueChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/DatePicker/DatePickerSelectedValueChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/DatePickerAutomationPeer/DatePickerAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Input/XamlUICommand/CommandResources.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    static constexpr picking::Names dateFields{ L"Year", L"Month", L"Day" };

    DatePicker::DatePicker()
    {
        initialize(MinYearDescriptor, box_value(DefaultMinYear()));
        initialize(MaxYearDescriptor, box_value(DefaultMaxYear()));
    }

    DatePicker::Value DatePicker::DefaultMinYear() { return picking::year_limit(-100); }
    DatePicker::Value DatePicker::DefaultMaxYear() { return picking::year_limit(100); }

    DatePicker::Peer DatePicker::OnCreateAutomationPeer()
    {
        return Automation::Peers::DatePickerAutomationPeer(self().as<Controls::DatePicker>());
    }

    DatePicker::Visual DatePicker::default_content() { return parts.build(dateFields); }

    void DatePicker::OnApplyTemplate()
    {
        parts.attach(self().as<Controls::Control>(), dateFields,
            [weak = get_weak()] { if (auto owner = weak.get()) owner->show(); },
            [weak = get_weak()](int field, int index)
            {
                if (auto owner = weak.get(); owner && !owner->parts.updating() && index >= 0) owner->select(field, index);
            });
        refresh();
    }

    void DatePicker::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (parts.shortcut(args) && IsEnabled())
        {
            args.Handled(true);
            show();
        }
    }

    void DatePicker::update_state(bool transitions)
    {
        picking::header(parts, *this, transitions);
        Xaml::VisualStateManager::GoToState(self().as<Controls::Control>(), SelectedDate() ? L"HasDate" : L"HasNoDate", transitions);
    }

    void DatePicker::replacing(Property const& key, Object const& old, Object const& next)
    {
        Control::replacing(key, old, next);
        if (&key == &CalendarIdentifierDescriptor) picking::calendar(unbox_value<hstring>(next));
        if (&key == &YearFormatDescriptor || &key == &MonthFormatDescriptor || &key == &DayFormatDescriptor)
            picking::formatter(unbox_value<hstring>(next), CalendarIdentifier(), Language());
    }

    void DatePicker::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            cancel_selection();
            parts.detach();
        }
        Control::replaced(key, old, next);
        if (&key == &SelectedDateDescriptor)
        {
            auto current = SelectedDate();
            auto value = current ? current.Value() : Value{};
            if (value != Date()) Date(value);
            else if (current && value == Value{}) SelectedDate(nullptr);
            return;
        }
        bool rangeChanged = &key == &MinYearDescriptor || &key == &MaxYearDescriptor || &key == &CalendarIdentifierDescriptor;
        if (&key == &DateDescriptor || rangeChanged)
        {
            auto value = Date();
            if (value != Value{})
            {
                auto [low, high] = picking::year_range(picking::calendar(CalendarIdentifier()), MinYear(), MaxYear());
                if (low <= high && (value < low || value > high))
                {
                    Date(std::clamp(value, low, high));
                    return;
                }
            }
            if (&key == &DateDescriptor)
            {
                auto previous = unbox_value<Value>(old);
                auto selected = SelectedDate();
                auto current = picking::nullable(value, Value{});
                if (!!selected != !!current || (selected && selected.Value() != value)) SelectedDate(current);
                if (applied) refresh();
                auto sender = self().as<Controls::DatePicker>();
                raise<winrt::Windows::Foundation::EventHandler<Controls::DatePickerValueChangedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.DatePicker.DateChanged", sender, make<DatePickerValueChangedEventArgs>(previous, value));
                raise<winrt::Windows::Foundation::TypedEventHandler<Controls::DatePicker, Controls::DatePickerSelectedValueChangedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.DatePicker.SelectedDateChanged", sender,
                    make<DatePickerSelectedValueChangedEventArgs>(picking::nullable(previous, Value{}), current));
                return;
            }
        }
        if (applied && (key.owner == L"Microsoft.UI.Xaml.Controls.DatePicker" || &key == &LanguageDescriptor ||
            &key == &IsEnabledDescriptor)) refresh();
    }

    void DatePicker::refresh()
    {
        auto identifier = CalendarIdentifier();
        auto value = picking::calendar(identifier);
        auto [low, high] = picking::year_range(value, MinYear(), MaxYear());
        auto selected = SelectedDate();
        auto language = Language();
        picking::Labels labels{ mux::runtime::command_string(5576, L"year"),
            mux::runtime::command_string(5575, L"month"), mux::runtime::command_string(5574, L"day") };
        auto order = picking::formatter(L"day month year", identifier, language).Patterns().GetAt(0);
        if (low <= high)
        {
            auto date = std::clamp(selected ? selected.Value() : winrt::clock::now(), low, high);
            std::array formats{ YearFormat(), MonthFormat(), DayFormat() };
            for (int field = 0; field < 3; ++field)
            {
                auto format = picking::formatter(formats[field], identifier, language);
                if (selected) labels[field] = format.Format(date);
                if (!parts.has_selector(field)) continue;
                picking::Parts::Values items;
                value.SetDateTime(date);
                int index = 0;
                if (field == 0)
                {
                    auto year = value.Year(), era = value.Era();
                    value.SetDateTime(high);
                    auto endYear = value.Year(), endEra = value.Era();
                    value.SetDateTime(low);
                    for (;;)
                    {
                        if (value.Year() == year && value.Era() == era) index = int(items.size());
                        items.push_back(box_value(format.Format(value.GetDateTime())));
                        if (value.Year() == endYear && value.Era() == endEra) break;
                        auto previous = value.GetDateTime();
                        value.AddYears(1);
                        if (value.GetDateTime() <= previous || value.GetDateTime() > high) break;
                    }
                }
                else if (field == 1)
                {
                    auto month = value.Month();
                    value.Day(value.FirstDayInThisMonth());
                    value.Month(value.FirstMonthInThisYear());
                    int count = value.NumberOfMonthsInThisYear();
                    for (int i = 0; i < count; ++i)
                    {
                        if (i) value.AddMonths(1);
                        if (value.Month() == month) index = i;
                        items.push_back(box_value(format.Format(value.GetDateTime())));
                    }
                }
                else
                {
                    index = value.Day() - value.FirstDayInThisMonth();
                    for (int day = value.FirstDayInThisMonth(); day <= value.LastDayInThisMonth(); ++day)
                    {
                        value.Day(day);
                        items.push_back(box_value(format.Format(value.GetDateTime())));
                    }
                }
                parts.options(field, std::move(items), index);
            }
        }
        else
        {
            for (int field = 0; field < 3; ++field) if (parts.has_selector(field)) parts.options(field, {}, -1);
        }
        parts.display(order, { L"{year", L"{month", L"{day" }, labels,
            { YearVisible(), MonthVisible(), DayVisible() }, Orientation(), !!selected);
        if (auto button = parts.button.get()) button.IsEnabled(IsEnabled() && low <= high);
        update_state(true);
    }

    void DatePicker::select(int field, int index)
    {
        auto value = picking::calendar(CalendarIdentifier());
        auto [low, high] = picking::year_range(value, MinYear(), MaxYear());
        if (low > high) return;
        auto selected = SelectedDate();
        value.SetDateTime(std::clamp(selected ? selected.Value() : winrt::clock::now(), low, high));
        auto day = value.Day(), month = value.Month();
        value.Day(value.FirstDayInThisMonth());
        if (field == 0)
        {
            auto target = picking::calendar(CalendarIdentifier());
            target.SetDateTime(low);
            target.AddYears(index);
            value.Month(value.FirstMonthInThisYear());
            value.Era(target.Era());
            value.Year(target.Year());
            if (value.FirstMonthInThisYear() <= value.LastMonthInThisYear())
                month = std::clamp(month, value.FirstMonthInThisYear(), value.LastMonthInThisYear());
            value.Month(month);
        }
        else if (field == 1)
        {
            value.Month(value.FirstMonthInThisYear());
            value.AddMonths(index);
        }
        else day = value.FirstDayInThisMonth() + index;
        value.Day(std::clamp(day, value.FirstDayInThisMonth(), value.LastDayInThisMonth()));
        SelectedDate(picking::nullable(value.GetDateTime(), Value{}));
    }

    void DatePicker::loaded(bool live, bool deferred)
    {
        if (!live) cancel_selection();
        Control::loaded(live, deferred);
    }

    void DatePicker::cancel_selection()
    {
        if (auto operation = selection.get())
        {
            selection.set(nullptr);
            operation.Cancel();
        }
    }

    void DatePicker::show()
    {
        auto target = parts.button.get();
        if (!target || !IsEnabled() || selection.get()) return;
        auto operation = mux::runtime::phone::XamlControlsGetDatePickerSelection(self().as<Controls::DatePicker>(), target);
        if (!operation) return;
        selection.set(operation);
        operation.Completed([weak = get_weak()](auto const& sender, winrt::Windows::Foundation::AsyncStatus status)
        {
            auto owner = weak.get();
            if (!owner || owner->selection.get() != sender) return;
            owner->selection.set(nullptr);
            if (status == winrt::Windows::Foundation::AsyncStatus::Completed)
                if (auto result = sender.GetResults()) owner->SelectedDate(result);
        });
    }

    hstring DatePicker::DefaultCalendarIdentifier() { return L"GregorianCalendar"; }

    hstring DatePicker::DefaultDayFormat() { return L"day"; }

    hstring DatePicker::DefaultMonthFormat() { return L"{month.full}"; }

    hstring DatePicker::DefaultYearFormat() { return L"year.full"; }

    bool DatePicker::DefaultDayVisible() { return true; }

    bool DatePicker::DefaultMonthVisible() { return true; }

    bool DatePicker::DefaultYearVisible() { return true; }

    Controls::Orientation DatePicker::DefaultOrientation() { return Controls::Orientation::Horizontal; }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
#define WINUI_XAML_DATEPICKER
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/DatePickerAutomationPeer/DatePickerAutomationPeer.cpp"
#undef WINUI_XAML_DATEPICKER
}
