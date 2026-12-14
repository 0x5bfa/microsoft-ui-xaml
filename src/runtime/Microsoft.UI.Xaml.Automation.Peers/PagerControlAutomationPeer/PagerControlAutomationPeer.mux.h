// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "Automation.Peers.PagerControlAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct PagerControlAutomationPeer : PagerControlAutomationPeerT<PagerControlAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::ISelectionProvider>
    {
        explicit PagerControlAutomationPeer(Controls::PagerControl const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Menu; }
        hstring GetClassNameCore() override { return hstring(name_of<Controls::PagerControl>()); }
        Object GetPatternCore(Pattern const& pattern) override
        {
            if (pattern == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
        bool CanSelectMultiple() { return false; }
        bool IsSelectionRequired() { return true; }
        com_array<Provider> GetSelection();
    };
}
