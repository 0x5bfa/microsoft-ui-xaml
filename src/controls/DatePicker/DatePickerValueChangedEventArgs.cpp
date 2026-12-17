// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.DatePickerValueChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    DatePickerValueChangedEventArgs::DatePickerValueChangedEventArgs(Value const& from, Value const& to) : previous(from), current(to) {}

    DatePickerValueChangedEventArgs::Value DatePickerValueChangedEventArgs::OldDate() const { return previous; }

    DatePickerValueChangedEventArgs::Value DatePickerValueChangedEventArgs::NewDate() const { return current; }
}
