// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TimePickerFlyout.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TimePickerFlyout : generated::TimePickerFlyoutT<TimePickerFlyout>
    {
        using Value = winrt::Windows::Foundation::TimeSpan;
        using Result = winrt::Windows::Foundation::IReference<Value>;
        winrt::Windows::Foundation::IAsyncOperation<Result> ShowAtAsync(Xaml::FrameworkElement const& target)
        {
            return show<Result>(target);
        }
        TimePickerFlyout() { initialize(TimeDescriptor, box_value(DefaultTime())); }
        static hstring DefaultClockIdentifier();
        static Value DefaultTime();
        static int32_t DefaultMinuteIncrement() { return 1; }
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
