// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.HyperlinkButtonAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct HyperlinkButtonAutomationPeer : generated::HyperlinkButtonAutomationPeerT<HyperlinkButtonAutomationPeer>
    {
        explicit HyperlinkButtonAutomationPeer(Controls::HyperlinkButton const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Hyperlink; }
        Object GetPatternCore(Pattern const& pattern) override
        {
            return pattern == Pattern::Invoke ? get_strong().as<Object>() : nullptr;
        }
        void Invoke();
    };
}
