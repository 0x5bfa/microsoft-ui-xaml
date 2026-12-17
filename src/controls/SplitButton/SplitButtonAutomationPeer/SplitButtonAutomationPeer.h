// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.SplitButtonAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct SplitButtonAutomationPeer : generated::SplitButtonAutomationPeerT<SplitButtonAutomationPeer>
    {
        explicit SplitButtonAutomationPeer(Controls::SplitButton const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        Object GetPatternCore(Pattern const&) override;
        Automation::ExpandCollapseState ExpandCollapseState();
        void Expand();
        void Collapse();
        void Invoke();
    };
}
