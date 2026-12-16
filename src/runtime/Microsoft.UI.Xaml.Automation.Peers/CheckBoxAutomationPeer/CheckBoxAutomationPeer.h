// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.CheckBoxAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct CheckBoxAutomationPeer : CheckBoxAutomationPeerT<CheckBoxAutomationPeer, ToggleButtonAutomationPeer>
    {
        using PeerBase = CheckBoxAutomationPeerT<CheckBoxAutomationPeer, ToggleButtonAutomationPeer>;
        explicit CheckBoxAutomationPeer(Controls::CheckBox const& value) : PeerBase(value) {}
        hstring GetClassNameCore() override { return L"CheckBox"; }
        Type GetAutomationControlTypeCore() override { return Type::CheckBox; }
    };
}
