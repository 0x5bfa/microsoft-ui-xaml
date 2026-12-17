// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "Automation.Peers.PagerControlAutomationPeer.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct PagerControlAutomationPeer : PagerControlAutomationPeerT<PagerControlAutomationPeer,
        FrameworkElementAutomationPeer, Automation::Provider::ISelectionProvider>
    {
        explicit PagerControlAutomationPeer(Controls::PagerControl const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        Object GetPatternCore(Pattern const& pattern) override;
        bool CanSelectMultiple();
        bool IsSelectionRequired();
        com_array<Provider> GetSelection();
    };
}
