// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DatePickerFlyout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DatePickerFlyout : generated::DatePickerFlyoutT<DatePickerFlyout>
    {
        using Value = winrt::Windows::Foundation::DateTime;
        using Result = winrt::Windows::Foundation::IReference<Value>;
        winrt::Windows::Foundation::IAsyncOperation<Result> ShowAtAsync(Xaml::FrameworkElement const& target)
        {
            return show<Result>(target);
        }
        DatePickerFlyout()
        {
            initialize(DateDescriptor, box_value(DefaultDate()));
            initialize(MinYearDescriptor, box_value(DefaultMinYear()));
            initialize(MaxYearDescriptor, box_value(DefaultMaxYear()));
        }
        static hstring DefaultCalendarIdentifier() { return L"GregorianCalendar"; }
        static Value DefaultDate() { return winrt::clock::now(); }
        static Value DefaultMinYear();
        static Value DefaultMaxYear();
        static bool DefaultDayVisible() { return true; }
        static bool DefaultMonthVisible() { return true; }
        static bool DefaultYearVisible() { return true; }
        static hstring DefaultDayFormat() { return L"day"; }
        static hstring DefaultMonthFormat() { return L"{month.full}"; }
        static hstring DefaultYearFormat() { return L"year.full"; }
        bool ShouldShowConfirmationButtons() override { return false; }
        Controls::Control CreatePresenter() override;
        void OnConfirmed() override;
    private:
        Value selection{};
        void change(int field, int step);
        void refresh();
        std::array<weak_ref<Controls::TextBlock>, 3> labels;
    };
}
