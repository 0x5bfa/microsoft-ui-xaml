// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

#include "Controls.Primitives.RangeBaseValueChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct RangeBaseValueChangedEventArgs : RangeBaseValueChangedEventArgsT<RangeBaseValueChangedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        RangeBaseValueChangedEventArgs(double before, double after) : oldValue(before), newValue(after) {}
        double OldValue() { return oldValue; }
        double NewValue() { return newValue; }
        double oldValue, newValue;
    };
}
