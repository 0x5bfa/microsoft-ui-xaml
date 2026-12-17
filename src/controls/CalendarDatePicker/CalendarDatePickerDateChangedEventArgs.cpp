// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.CalendarDatePickerDateChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    CalendarDatePickerDateChangedEventArgs::CalendarDatePickerDateChangedEventArgs(Value const& from, Value const& to) : previous(from), current(to) {}

    CalendarDatePickerDateChangedEventArgs::Value CalendarDatePickerDateChangedEventArgs::OldDate() const { return previous; }

    CalendarDatePickerDateChangedEventArgs::Value CalendarDatePickerDateChangedEventArgs::NewDate() const { return current; }
}
