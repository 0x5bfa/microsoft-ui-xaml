// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.DatePickedEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct DatePickedEventArgs : generated::DatePickedEventArgsT<DatePickedEventArgs>
    {
        using Value = winrt::Windows::Foundation::DateTime;
        DatePickedEventArgs() = default;
        DatePickedEventArgs(Value from, Value to) : previous(from), current(to) {}
        Value OldDate() const { return previous; }
        Value NewDate() const { return current; }
    private:
        Value previous{}, current{};
    };
}
