// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.RepeatButtonAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct RepeatButtonAutomationPeer : generated::RepeatButtonAutomationPeerT<RepeatButtonAutomationPeer>
    {
        explicit RepeatButtonAutomationPeer(Controls::Primitives::RepeatButton const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"RepeatButton"; }
        Object GetPatternCore(Pattern const& pattern) override
        {
            return pattern == Pattern::Invoke ? get_strong().as<Object>() : ButtonBaseAutomationPeer::GetPatternCore(pattern);
        }
        void Invoke();
    };
}
