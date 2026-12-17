// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TimePickerSelectedValueChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TimePickerSelectedValueChangedEventArgs::TimePickerSelectedValueChangedEventArgs(Value const& from, Value const& to) : previous(from), current(to) {}

    TimePickerSelectedValueChangedEventArgs::Value TimePickerSelectedValueChangedEventArgs::OldTime() const { return previous; }

    TimePickerSelectedValueChangedEventArgs::Value TimePickerSelectedValueChangedEventArgs::NewTime() const { return current; }
}
