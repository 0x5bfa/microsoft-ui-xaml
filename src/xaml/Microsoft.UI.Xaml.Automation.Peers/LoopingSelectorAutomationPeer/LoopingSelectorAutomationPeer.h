// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.LoopingSelectorAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct LoopingSelectorAutomationPeer : generated::LoopingSelectorAutomationPeerT<LoopingSelectorAutomationPeer>
    {
        explicit LoopingSelectorAutomationPeer(Controls::Primitives::LoopingSelector const& value);
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const&) override;
        bool CanSelectMultiple();
        bool IsSelectionRequired();
        com_array<Provider> GetSelection();
        bool HorizontallyScrollable();
        bool VerticallyScrollable();
        double HorizontalScrollPercent();
        double HorizontalViewSize();
        double VerticalViewSize();
        double VerticalScrollPercent();
        void Scroll(Automation::ScrollAmount, Automation::ScrollAmount);
        void SetScrollPercent(double, double);
        Provider FindItemByProperty(Provider const&, Automation::AutomationProperty const&, Object const&);
        collections::IVector<Peer> GetChildrenCore() override;
        std::vector<std::unique_ptr<mux::runtime::tracker_ref<Peer>>> entries;
    };
}
