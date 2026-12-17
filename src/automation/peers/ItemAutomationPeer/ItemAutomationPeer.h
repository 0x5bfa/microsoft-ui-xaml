// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ItemAutomationPeer : generated::ItemAutomationPeerT<ItemAutomationPeer>
    {
        ItemAutomationPeer() = default;
        ItemAutomationPeer(Object const& value, Peers::ItemsControlAutomationPeer const& parent);
        void initialize_item(Object const& value, Peers::ItemsControlAutomationPeer const& parent);
        Object Item();
        Peers::ItemsControlAutomationPeer ItemsControlAutomationPeer();
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const&) override;
        hstring GetNameCore() override;
        int32_t GetPositionInSetCore() override;
        int32_t GetSizeOfSetCore() override;
        virtual void Realize();
        void attach(Xaml::UIElement const& container);
    private:
        mux::runtime::tracker_ref<Object> item{ tracking };
        weak_ref<Peers::ItemsControlAutomationPeer> itemsPeer;
    };
}
