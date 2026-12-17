// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TIMEPICKER)
    hstring TimePickerAutomationPeer::GetNameCore()
    {
        if (auto name = FrameworkElementAutomationPeer::GetNameCore(); !name.empty()) return name;
        if (auto picker = Owner().try_as<Controls::TimePicker>())
            if (auto header = picker.Header()) return mux::runtime::item_text(header);
        return mux::runtime::command_string(5272, L"time picker");
    }
#else
#include "Automation.Peers.TimePickerAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    TimePickerAutomationPeer::TimePickerAutomationPeer(Controls::TimePicker const& value) { owner = value; }

    hstring TimePickerAutomationPeer::GetClassNameCore() { return L"TimePicker"; }

    TimePickerAutomationPeer::Type TimePickerAutomationPeer::GetAutomationControlTypeCore() { return Type::Group; }
}
#endif
