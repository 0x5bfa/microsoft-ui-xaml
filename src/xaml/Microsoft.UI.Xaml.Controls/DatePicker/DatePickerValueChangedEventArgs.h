// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DatePickerValueChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DatePickerValueChangedEventArgs : DatePickerValueChangedEventArgsT<DatePickerValueChangedEventArgs>
    {
        using Value = winrt::Windows::Foundation::DateTime;
        DatePickerValueChangedEventArgs(Value const& from, Value const& to);
        Value OldDate() const;
        Value NewDate() const;

    private:
        Value const previous, current;
    };
}
