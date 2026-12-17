// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ListViewBaseAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListViewBaseAutomationPeer : generated::ListViewBaseAutomationPeerT<ListViewBaseAutomationPeer>
    {
        ListViewBaseAutomationPeer() = default;
        explicit ListViewBaseAutomationPeer(Controls::ListViewBase const& value) { owner = value; }
        Object GetPatternCore(Pattern const&) override;
        collections::IVector<Peer> GetChildrenCore() override;
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const&) override;
        bool IsOffscreenCore() override;
        hstring DropEffect();
        com_array<hstring> DropEffects() { return { DropEffect() }; }
    };
}
