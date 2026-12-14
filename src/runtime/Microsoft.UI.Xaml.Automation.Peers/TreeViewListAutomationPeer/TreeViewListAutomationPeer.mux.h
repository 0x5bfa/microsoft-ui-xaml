// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.TreeViewListAutomationPeer.g.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ListViewAutomationPeer/ListViewAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct TreeViewListAutomationPeer : TreeViewListAutomationPeerT<TreeViewListAutomationPeer, ListViewAutomationPeer>
    {
        using Base = TreeViewListAutomationPeerT<TreeViewListAutomationPeer, ListViewAutomationPeer>;
        explicit TreeViewListAutomationPeer(Controls::TreeViewList const& value) : Base(value) {}
        Object GetPatternCore(Pattern const&) override;
        Type GetAutomationControlTypeCore() override { return Type::Tree; }
        hstring GetClassNameCore() override { return L"TreeViewList"; }
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const& item) override
        {
            return Peers::TreeViewItemDataAutomationPeer(item, get_strong().as<Peers::TreeViewListAutomationPeer>());
        }
    };
}
