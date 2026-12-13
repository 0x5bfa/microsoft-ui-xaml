// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DatePickerValueChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DatePickerValueChangedEventArgs : DatePickerValueChangedEventArgsT<DatePickerValueChangedEventArgs>
    {
        using Value = winrt::Windows::Foundation::DateTime;
        DatePickerValueChangedEventArgs(Value const& from, Value const& to) : previous(from), current(to) {}
        Value OldDate() const { return previous; }
        Value NewDate() const { return current; }

    private:
        Value const previous, current;
    };
}
