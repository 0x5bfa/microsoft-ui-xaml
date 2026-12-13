// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.RepeaterAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct RepeaterAutomationPeer : generated::RepeaterAutomationPeerT<RepeaterAutomationPeer>
    {
        explicit RepeaterAutomationPeer(Controls::ItemsRepeater const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Group; }
        collections::IVector<Peer> GetChildrenCore() override;
    };
}
