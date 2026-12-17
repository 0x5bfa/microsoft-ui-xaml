// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NumberBoxValueChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NumberBoxValueChangedEventArgs : NumberBoxValueChangedEventArgsT<NumberBoxValueChangedEventArgs>
    {
        NumberBoxValueChangedEventArgs(double oldValue, double newValue) : previous(oldValue), current(newValue) {}
        double OldValue() const { return previous; }
        double NewValue() const { return current; }
    private:
        double const previous, current;
    };
}
