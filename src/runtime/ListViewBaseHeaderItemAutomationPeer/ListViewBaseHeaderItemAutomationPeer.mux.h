// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ListViewBaseHeaderItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListViewBaseHeaderItemAutomationPeer : generated::ListViewBaseHeaderItemAutomationPeerT<ListViewBaseHeaderItemAutomationPeer>
    {
        ListViewBaseHeaderItemAutomationPeer() = default;
        explicit ListViewBaseHeaderItemAutomationPeer(Controls::ListViewBaseHeaderItem const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"ListViewBaseHeaderItem"; }
        Type GetAutomationControlTypeCore() override { return Type::Group; }
        collections::IVector<Peer> GetChildrenCore() override;
        Object GetPatternCore(Pattern const&) override;
        int32_t GetPositionInSetCore() override;
        int32_t GetSizeOfSetCore() override;
        Rect GetBoundingRectangleCore() override;
    };
}
