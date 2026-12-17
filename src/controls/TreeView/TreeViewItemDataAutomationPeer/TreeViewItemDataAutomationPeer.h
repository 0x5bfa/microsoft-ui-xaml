// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.TreeViewItemDataAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct TreeViewItemDataAutomationPeer : generated::TreeViewItemDataAutomationPeerT<TreeViewItemDataAutomationPeer>
    {
        TreeViewItemDataAutomationPeer(Object const& value, Peers::TreeViewListAutomationPeer const& parent);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        Object GetPatternCore(Pattern const&) override;
        int32_t GetPositionInSetCore() override;
        int32_t GetSizeOfSetCore() override;
        int32_t GetLevelCore() override;
        Automation::ExpandCollapseState ExpandCollapseState();
        void Collapse();
        void Expand();
    private:
        Peers::TreeViewItemAutomationPeer row_peer();
        Controls::TreeViewNode node();
    };
}
