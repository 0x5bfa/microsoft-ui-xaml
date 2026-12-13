// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ExpanderAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ExpanderAutomationPeer : generated::ExpanderAutomationPeerT<ExpanderAutomationPeer>
    {
        explicit ExpanderAutomationPeer(Controls::Expander const& value) { owner = value; }
        Object GetPatternCore(Pattern const&) override;
        Type GetAutomationControlTypeCore() override { return Type::Button; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::Expander>()); }
        bool HasKeyboardFocusCore() override;
        bool IsKeyboardFocusableCore() override;
        Peer GetPeerFromPointCore(Point const&) override;
        collections::IVector<Peer> GetChildrenCore() override;
        Automation::ExpandCollapseState ExpandCollapseState();
        void Expand();
        void Collapse();
    private:
        Peer TogglePeer();
    };
}
