// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.NumberBoxValueChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    NumberBoxValueChangedEventArgs::NumberBoxValueChangedEventArgs(double oldValue, double newValue) : previous(oldValue), current(newValue) {}

    double NumberBoxValueChangedEventArgs::OldValue() const { return previous; }

    double NumberBoxValueChangedEventArgs::NewValue() const { return current; }
}
