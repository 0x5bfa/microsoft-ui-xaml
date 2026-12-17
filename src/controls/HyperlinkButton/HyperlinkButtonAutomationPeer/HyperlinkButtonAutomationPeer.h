// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.HyperlinkButtonAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct HyperlinkButtonAutomationPeer : generated::HyperlinkButtonAutomationPeerT<HyperlinkButtonAutomationPeer>
    {
        explicit HyperlinkButtonAutomationPeer(Controls::HyperlinkButton const& value);
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const& pattern) override;
        void Invoke();
    };
}
