// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.DatePickerAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct DatePickerAutomationPeer : generated::DatePickerAutomationPeerT<DatePickerAutomationPeer>
    {
        explicit DatePickerAutomationPeer(Controls::DatePicker const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"DatePicker"; }
        Type GetAutomationControlTypeCore() override { return Type::Group; }
        hstring GetNameCore() override;
    };
}
