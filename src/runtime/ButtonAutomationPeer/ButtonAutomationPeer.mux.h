// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ButtonAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ButtonAutomationPeer : generated::ButtonAutomationPeerT<ButtonAutomationPeer>
    {
        explicit ButtonAutomationPeer(Controls::Button const& value) { owner = value; }
        Object GetPatternCore(Pattern const&) override;
        void Invoke();
    };
}
