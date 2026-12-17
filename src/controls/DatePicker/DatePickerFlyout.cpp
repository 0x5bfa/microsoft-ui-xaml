// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_DATETIMEPICKERS)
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
#else
#include "Controls.DatePickerFlyout.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    winrt::Windows::Foundation::IAsyncOperation<DatePickerFlyout::Result> DatePickerFlyout::ShowAtAsync(Xaml::FrameworkElement const& target)
    {
            return show<Result>(target);
        }

    DatePickerFlyout::DatePickerFlyout()
    {
            initialize(DateDescriptor, box_value(DefaultDate()));
            initialize(MinYearDescriptor, box_value(DefaultMinYear()));
            initialize(MaxYearDescriptor, box_value(DefaultMaxYear()));
        }

    hstring DatePickerFlyout::DefaultCalendarIdentifier() { return L"GregorianCalendar"; }

    DatePickerFlyout::Value DatePickerFlyout::DefaultDate() { return winrt::clock::now(); }

    bool DatePickerFlyout::DefaultDayVisible() { return true; }

    bool DatePickerFlyout::DefaultMonthVisible() { return true; }

    bool DatePickerFlyout::DefaultYearVisible() { return true; }

    hstring DatePickerFlyout::DefaultDayFormat() { return L"day"; }

    hstring DatePickerFlyout::DefaultMonthFormat() { return L"{month.full}"; }

    hstring DatePickerFlyout::DefaultYearFormat() { return L"year.full"; }

    bool DatePickerFlyout::ShouldShowConfirmationButtons() { return false; }
}
#endif
