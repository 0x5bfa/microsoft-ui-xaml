// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.DatePickedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    DatePickedEventArgs::DatePickedEventArgs(Value from, Value to) : previous(from), current(to) {}

    DatePickedEventArgs::Value DatePickedEventArgs::OldDate() const { return previous; }

    DatePickedEventArgs::Value DatePickedEventArgs::NewDate() const { return current; }
}
