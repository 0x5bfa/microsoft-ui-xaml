// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TimePickerSelectedValueChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TimePickerSelectedValueChangedEventArgs : TimePickerSelectedValueChangedEventArgsT<TimePickerSelectedValueChangedEventArgs>
    {
        using Value = winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::TimeSpan>;
        TimePickerSelectedValueChangedEventArgs(Value const& from, Value const& to);
        Value OldTime() const;
        Value NewTime() const;

    private:
        Value const previous, current;
    };
}
