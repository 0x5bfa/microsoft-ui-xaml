// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Globalization.DateTimeFormatting.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation::picking
{
    using Calendar = winrt::Windows::Globalization::Calendar;
    using Formatter = winrt::Windows::Globalization::DateTimeFormatting::DateTimeFormatter;
    using Date = winrt::Windows::Foundation::DateTime;
    using Time = winrt::Windows::Foundation::TimeSpan;

    inline Calendar calendar(hstring const& identifier)
    {
        Calendar result;
        result.ChangeCalendarSystem(identifier);
        result.ChangeClock(L"24HourClock");
        return result;
    }

    inline Formatter formatter(hstring const& pattern, hstring const& identifier,
        hstring const& language, hstring const& clock = {})
    {
        Formatter format(pattern);
        auto languages = format.Languages();
        if (!language.empty()) languages = single_threaded_vector<hstring>({ language }).GetView();
        return Formatter(pattern, languages, format.GeographicRegion(), identifier,
            clock.empty() ? format.Clock() : clock);
    }

    inline Date year_limit(int offset)
    {
        auto value = calendar(L"GregorianCalendar");
        value.SetToNow();
        value.AddYears(offset);
        return value.GetDateTime();
    }

    inline Date year_edge(Calendar const& value, Date date, bool last)
    {
        value.SetDateTime(date);
        value.Day(value.FirstDayInThisMonth());
        value.Month(last ? value.LastMonthInThisYear() : value.FirstMonthInThisYear());
        value.Day(last ? value.LastDayInThisMonth() : value.FirstDayInThisMonth());
        return value.GetDateTime();
    }

    inline std::pair<Date, Date> default_limits()
    {
        static auto const limits = []
        {
            auto value = calendar(L"GregorianCalendar");
            auto first = year_edge(value, year_limit(-100), false);
            value.AddYears(200);
            auto last = year_edge(value, value.GetDateTime(), true);
            return std::pair{ first, last };
        }();
        return limits;
    }

    inline std::pair<Date, Date> supported_range(Calendar const& value, Date minimum, Date maximum)
    {
        value.SetToMin();
        auto low = value.GetDateTime();
        value.SetToMax();
        auto high = value.GetDateTime();
        return { std::clamp(minimum, low, high), std::clamp(maximum, low, high) };
    }

    inline std::pair<Date, Date> year_range(Calendar const& value, Date minimum, Date maximum)
    {
        auto [first, last] = supported_range(value, minimum, maximum);
        if (first > last) return { first, last };
        year_edge(value, first, false);
        value.Hour(12);
        value.Minute(0);
        value.Second(0);
        first = value.GetDateTime();
        return { first, year_edge(value, last, true) };
    }

    template<class T> winrt::Windows::Foundation::IReference<T> nullable(T value, T sentinel)
    {
        if (value == sentinel) return nullptr;
        return box_value(value).template as<winrt::Windows::Foundation::IReference<T>>();
    }

    inline Time normalize(Time value, int32_t increment)
    {
        using namespace std::chrono;
        if (value == Time{ -1 }) return value;
        if (value < Time{} || increment < 0 || increment > 59) throw hresult_invalid_argument();
        auto total = duration_cast<minutes>(value).count() % 1440;
        return minutes(total - total % 60 % (increment ? increment : 60));
    }
}
