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
        winrt::Windows::Foundation::IAsyncOperation<Result> ShowAtAsync(Xaml::FrameworkElement const& target);
        DatePickerFlyout();
        static hstring DefaultCalendarIdentifier();
        static Value DefaultDate();
        static Value DefaultMinYear();
        static Value DefaultMaxYear();
        static bool DefaultDayVisible();
        static bool DefaultMonthVisible();
        static bool DefaultYearVisible();
        static hstring DefaultDayFormat();
        static hstring DefaultMonthFormat();
        static hstring DefaultYearFormat();
        bool ShouldShowConfirmationButtons() override;
        Controls::Control CreatePresenter() override;
        void OnConfirmed() override;
    private:
        Value selection{};
        void change(int field, int step);
        void refresh();
        std::array<weak_ref<Controls::TextBlock>, 3> labels;
    };
}
