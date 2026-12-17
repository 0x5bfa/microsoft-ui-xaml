// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_DATEPICKER)
    hstring DatePickerAutomationPeer::GetNameCore()
    {
        if (auto name = FrameworkElementAutomationPeer::GetNameCore(); !name.empty()) return name;
        if (auto picker = Owner().try_as<Controls::DatePicker>())
            if (auto header = picker.Header()) return mux::runtime::item_text(header);
        return mux::runtime::command_string(5271, L"date picker");
    }
#else
#include "Automation.Peers.DatePickerAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    DatePickerAutomationPeer::DatePickerAutomationPeer(Controls::DatePicker const& value) { owner = value; }

    hstring DatePickerAutomationPeer::GetClassNameCore() { return L"DatePicker"; }

    DatePickerAutomationPeer::Type DatePickerAutomationPeer::GetAutomationControlTypeCore() { return Type::Group; }
}
#endif
