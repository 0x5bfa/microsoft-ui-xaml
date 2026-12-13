// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ItemsControlAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ItemsControlAutomationPeer : generated::ItemsControlAutomationPeerT<ItemsControlAutomationPeer>
    {
        ItemsControlAutomationPeer() = default;
        explicit ItemsControlAutomationPeer(Controls::ItemsControl const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::List; }
        Object GetPatternCore(Pattern const& kind) override;
        collections::IVector<Peer> GetChildrenCore() override;
        Peers::ItemAutomationPeer CreateItemAutomationPeer(Object const& item);
        virtual Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const& item);
        Provider FindItemByProperty(Provider const&, Automation::AutomationProperty const&, Object const&);
    private:
        std::vector<std::unique_ptr<mux::runtime::tracker_ref<Peers::ItemAutomationPeer>>> children;
    };
}
