// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.NavigationViewItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct NavigationViewItemAutomationPeer : generated::NavigationViewItemAutomationPeerT<NavigationViewItemAutomationPeer>
    {
        explicit NavigationViewItemAutomationPeer(Controls::NavigationViewItem const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::ListItem; }
        hstring GetNameCore() override;
        Object GetPatternCore(Pattern const&) override;
        Automation::ExpandCollapseState ExpandCollapseState();
        void Collapse();
        void Expand();
    };
}
