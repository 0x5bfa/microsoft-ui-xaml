// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ToggleButtonAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ToggleButtonAutomationPeer : generated::ToggleButtonAutomationPeerT<ToggleButtonAutomationPeer>
    {
        explicit ToggleButtonAutomationPeer(Controls::Primitives::ToggleButton const& value) { owner = value; }
        Object GetPatternCore(Pattern const&) override;
        Automation::ToggleState ToggleState();
        void Toggle();
    };
}
