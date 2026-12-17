// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.TimePickerValueChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TimePickerValueChangedEventArgs::TimePickerValueChangedEventArgs(Value const& from, Value const& to) : previous(from), current(to) {}

    TimePickerValueChangedEventArgs::Value TimePickerValueChangedEventArgs::OldTime() const { return previous; }

    TimePickerValueChangedEventArgs::Value TimePickerValueChangedEventArgs::NewTime() const { return current; }
}
