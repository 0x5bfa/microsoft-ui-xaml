// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ButtonAutomationPeer/ButtonAutomationPeer.mux.h"
#include "Automation.Peers.DropDownButtonAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    // Forward the owner to the non-default-constructible ButtonAutomationPeer.
    struct DropDownButtonAutomationPeer : DropDownButtonAutomationPeerT<DropDownButtonAutomationPeer, ButtonAutomationPeer>
    {
        using Base = DropDownButtonAutomationPeerT<DropDownButtonAutomationPeer, ButtonAutomationPeer>;
        explicit DropDownButtonAutomationPeer(Controls::DropDownButton const& value) : Base(value.as<Controls::Button>()) {}
        hstring GetClassNameCore() override { return hstring(name_of<Controls::DropDownButton>()); }
        Object GetPatternCore(Pattern const&) override;
        Automation::ExpandCollapseState ExpandCollapseState();
        void Expand();
        void Collapse();
    };
}
