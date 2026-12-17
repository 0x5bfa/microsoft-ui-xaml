// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ToggleSplitButtonAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ToggleSplitButtonAutomationPeer : generated::ToggleSplitButtonAutomationPeerT<ToggleSplitButtonAutomationPeer>
    {
        explicit ToggleSplitButtonAutomationPeer(Controls::ToggleSplitButton const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::SplitButton; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::ToggleSplitButton>()); }
        Object GetPatternCore(Pattern const&) override;
        Automation::ExpandCollapseState ExpandCollapseState();
        void Expand();
        void Collapse();
        Automation::ToggleState ToggleState();
        void Toggle();
    };
}
