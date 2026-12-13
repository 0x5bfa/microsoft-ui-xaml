// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.TimePickerAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct TimePickerAutomationPeer : generated::TimePickerAutomationPeerT<TimePickerAutomationPeer>
    {
        explicit TimePickerAutomationPeer(Controls::TimePicker const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"TimePicker"; }
        Type GetAutomationControlTypeCore() override { return Type::Group; }
        hstring GetNameCore() override;
    };
}
