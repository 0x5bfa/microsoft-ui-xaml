// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.NavigationViewAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct NavigationViewAutomationPeer : generated::NavigationViewAutomationPeerT<NavigationViewAutomationPeer>
    {
        explicit NavigationViewAutomationPeer(Controls::NavigationView const& value) { owner = value; }
        Object GetPatternCore(Pattern const&) override;
        Type GetAutomationControlTypeCore() override { return Type::Pane; }
    };
}
