// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NumberBoxValueChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NumberBoxValueChangedEventArgs : NumberBoxValueChangedEventArgsT<NumberBoxValueChangedEventArgs>
    {
        NumberBoxValueChangedEventArgs(double oldValue, double newValue);
        double OldValue() const;
        double NewValue() const;
    private:
        double const previous, current;
    };
}
