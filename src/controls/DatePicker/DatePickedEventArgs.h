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
        DatePickedEventArgs(Value from, Value to);
        Value OldDate() const;
        Value NewDate() const;
    private:
        Value previous{}, current{};
    };
}
