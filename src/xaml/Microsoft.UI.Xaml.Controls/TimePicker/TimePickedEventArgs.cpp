// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TimePickedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TimePickedEventArgs::TimePickedEventArgs(Value from, Value to) : previous(from), current(to) {}

    TimePickedEventArgs::Value TimePickedEventArgs::OldTime() const { return previous; }

    TimePickedEventArgs::Value TimePickedEventArgs::NewTime() const { return current; }
}
