// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TimePickedEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TimePickedEventArgs : generated::TimePickedEventArgsT<TimePickedEventArgs>
    {
        using Value = winrt::Windows::Foundation::TimeSpan;
        TimePickedEventArgs() = default;
        TimePickedEventArgs(Value from, Value to) : previous(from), current(to) {}
        Value OldTime() const { return previous; }
        Value NewTime() const { return current; }
    private:
        Value previous{}, current{};
    };
}
