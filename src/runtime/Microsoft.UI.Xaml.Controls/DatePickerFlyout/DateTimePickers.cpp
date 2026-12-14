// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DatePickerFlyout/DatePickedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DatePickerFlyout/DatePickerFlyout.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/DatePickerFlyoutPresenter/DatePickerFlyoutPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/PickerFlyoutBase/PickerFlyoutBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TimePickerFlyout/TimePickedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TimePickerFlyout/TimePickerFlyout.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TimePickerFlyoutPresenter/TimePickerFlyoutPresenter.mux.h"
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Globalization.DateTimeFormatting.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Calendar = winrt::Windows::Globalization::Calendar;
    using Formatter = winrt::Windows::Globalization::DateTimeFormatting::DateTimeFormatter;
    using Picker = Primitives::implementation::PickerFlyoutBase;

    static auto year_limit(int delta)
    {
        Calendar calendar;
        calendar.SetToNow();
        calendar.AddYears(delta);
        return calendar.GetDateTime();
    }

    DatePickerFlyout::Value DatePickerFlyout::DefaultMinYear() { return year_limit(-50); }
    DatePickerFlyout::Value DatePickerFlyout::DefaultMaxYear() { return year_limit(50); }

    Controls::Control DatePickerFlyout::CreatePresenter()
    {
        if (MinYear() > MaxYear()) throw hresult_invalid_argument();
        selection = std::clamp(Date(), MinYear(), MaxYear());
        Controls::StackPanel row;
        row.Orientation(Controls::Orientation::Horizontal);
        auto pattern = Formatter(L"day month year").Patterns().GetAt(0);
        std::wstring_view order{ pattern };
        std::array positions{ order.find(L"{year"), order.find(L"{month"), order.find(L"{day") };
        std::array indexes{ 0, 1, 2 };
        std::sort(indexes.begin(), indexes.end(), [&](int a, int b) { return positions[a] < positions[b]; });
        std::array visible{ YearVisible(), MonthVisible(), DayVisible() };
        static constexpr uint32_t ids[]{ 5233, 5232, 5231 };
        static constexpr wchar_t const* names[]{ L"year", L"month", L"day" };
        labels = {};
        for (auto index : indexes)
            if (visible[index]) row.Children().Append(field(labels[index],
                mux::runtime::localized_string(ids[index], names[index], mux::runtime::StringTable::Phone), [index](Picker& owner, int step)
            {
                static_cast<DatePickerFlyout&>(owner).change(index, step);
            }));
        refresh();
        auto view = make_self<DatePickerFlyoutPresenter>();
        view->panel.set(panel_for(row, true, true));
        return view.as<Controls::Control>();
    }

    void DatePickerFlyout::refresh()
    {
        std::array formats{ YearFormat(), MonthFormat(), DayFormat() };
        Calendar calendar;
        for (size_t index = 0; index < labels.size(); ++index)
            if (auto label = labels[index].get())
            {
                Formatter format(formats[index]);
                Formatter localized(formats[index], format.Languages(), format.GeographicRegion(),
                    CalendarIdentifier(), calendar.GetClock());
                label.Text(localized.Format(selection));
            }
    }

    void DatePickerFlyout::change(int index, int step)
    {
        Calendar calendar;
        calendar.ChangeCalendarSystem(CalendarIdentifier());
        calendar.SetDateTime(selection);
        if (index == 0) calendar.AddYears(step);
        else if (index == 1) calendar.AddMonths(step);
        else calendar.AddDays(step);
        auto low = MinYear(), high = MaxYear();
        if (low <= high) selection = std::clamp(calendar.GetDateTime(), low, high);
        refresh();
    }

    void DatePickerFlyout::OnConfirmed()
    {
        auto old = Date();
        Date(selection);
        auto value = Date();
        complete(box_value(value));
        using Args = Controls::DatePickedEventArgs;
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::DatePickerFlyout, Args>>(
            L"Microsoft.UI.Xaml.Controls.DatePickerFlyout.DatePicked", get_strong().as<Controls::DatePickerFlyout>(),
            make<DatePickedEventArgs>(old, value));
        Hide();
    }

    hstring TimePickerFlyout::DefaultClockIdentifier() { return Calendar{}.GetClock(); }

    TimePickerFlyout::Value TimePickerFlyout::DefaultTime()
    {
        Calendar calendar;
        calendar.ChangeClock(L"24HourClock");
        calendar.SetToNow();
        return std::chrono::minutes(calendar.Hour() * 60 + calendar.Minute());
    }

    Controls::Control TimePickerFlyout::CreatePresenter()
    {
        using namespace std::chrono;
        if (MinuteIncrement() < 0 || MinuteIncrement() > 59) throw hresult_invalid_argument();
        auto value = Time();
        if (value == -minutes(1)) value = DefaultTime();
        if (value < minutes(0) || value >= hours(24)) throw hresult_invalid_argument();
        int step = MinuteIncrement() ? MinuteIncrement() : 60;
        auto total = duration_cast<minutes>(value).count();
        selection = minutes(total - total % 60 % step);
        Controls::StackPanel row;
        row.Orientation(Controls::Orientation::Horizontal);
        labels = {};
        int count = ClockIdentifier() == L"12HourClock" ? 3 : 2;
        static constexpr uint32_t ids[]{ 5236, 5235, 5237 };
        static constexpr wchar_t const* names[]{ L"hour", L"minute", L"period" };
        for (int index = 0; index < count; ++index)
            row.Children().Append(field(labels[index],
                mux::runtime::localized_string(ids[index], names[index], mux::runtime::StringTable::Phone), [index](Picker& owner, int step)
            {
                static_cast<TimePickerFlyout&>(owner).change(index, step);
            }));
        refresh();
        auto view = make_self<TimePickerFlyoutPresenter>();
        view->panel.set(panel_for(row, true, true));
        return view.as<Controls::Control>();
    }

    void TimePickerFlyout::refresh()
    {
        Calendar calendar;
        calendar.ChangeClock(L"24HourClock");
        int total = int(std::chrono::duration_cast<std::chrono::minutes>(selection).count());
        calendar.Hour(total / 60);
        calendar.Minute(total % 60);
        calendar.ChangeClock(ClockIdentifier());
        if (auto hour = labels[0].get()) hour.Text(calendar.HourAsString());
        if (auto minute = labels[1].get()) minute.Text(calendar.MinuteAsPaddedString(2));
        if (auto period = labels[2].get()) period.Text(calendar.PeriodAsString());
    }

    void TimePickerFlyout::change(int index, int step)
    {
        using namespace std::chrono;
        auto total = duration_cast<minutes>(selection).count();
        if (index == 1)
        {
            int increment = MinuteIncrement();
            if (increment <= 0 || increment > 59) return;
            int count = 1 + 59 / increment;
            total = total / 60 * 60 + ((total % 60 / increment + count + step) % count) * increment;
        }
        else total = (total + 1440 + step * (index == 2 ? 720 : 60)) % 1440;
        selection = minutes(total);
        refresh();
    }

    void TimePickerFlyout::OnConfirmed()
    {
        auto old = Time();
        Time(selection);
        auto value = Time();
        complete(box_value(value));
        using Args = Controls::TimePickedEventArgs;
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::TimePickerFlyout, Args>>(
            L"Microsoft.UI.Xaml.Controls.TimePickerFlyout.TimePicked", get_strong().as<Controls::TimePickerFlyout>(),
            make<TimePickedEventArgs>(old, value));
        Hide();
    }
}
