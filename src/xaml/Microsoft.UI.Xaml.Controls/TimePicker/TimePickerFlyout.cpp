// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_DATETIMEPICKERS)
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
#else
#include "Controls.TimePickerFlyout.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    winrt::Windows::Foundation::IAsyncOperation<TimePickerFlyout::Result> TimePickerFlyout::ShowAtAsync(Xaml::FrameworkElement const& target)
    {
            return show<Result>(target);
        }

    TimePickerFlyout::TimePickerFlyout() { initialize(TimeDescriptor, box_value(DefaultTime())); }

    int32_t TimePickerFlyout::DefaultMinuteIncrement() { return 1; }

    bool TimePickerFlyout::ShouldShowConfirmationButtons() { return false; }
}
#endif
