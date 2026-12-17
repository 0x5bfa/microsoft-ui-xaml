// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.DatePickerSelectedValueChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    DatePickerSelectedValueChangedEventArgs::DatePickerSelectedValueChangedEventArgs(Value const& from, Value const& to) : previous(from), current(to) {}

    DatePickerSelectedValueChangedEventArgs::Value DatePickerSelectedValueChangedEventArgs::OldDate() const { return previous; }

    DatePickerSelectedValueChangedEventArgs::Value DatePickerSelectedValueChangedEventArgs::NewDate() const { return current; }
}
