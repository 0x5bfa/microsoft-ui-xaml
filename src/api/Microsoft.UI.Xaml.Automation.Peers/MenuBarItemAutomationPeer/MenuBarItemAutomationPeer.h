// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.MenuBarItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct MenuBarItemAutomationPeer : generated::MenuBarItemAutomationPeerT<MenuBarItemAutomationPeer>
    {
        explicit MenuBarItemAutomationPeer(Controls::MenuBarItem const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::MenuItem; }
        hstring GetNameCore() override;
        Object GetPatternCore(Pattern const&) override;
        Automation::ExpandCollapseState ExpandCollapseState();
        void Invoke();
        void Expand();
        void Collapse();
    };
}
