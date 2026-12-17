// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.RangeBaseValueChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    RangeBaseValueChangedEventArgs::RangeBaseValueChangedEventArgs(double before, double after) : oldValue(before), newValue(after) {}

    double RangeBaseValueChangedEventArgs::OldValue() { return oldValue; }

    double RangeBaseValueChangedEventArgs::NewValue() { return newValue; }
}
