// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.TabViewAutomationPeer.g.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct TabViewAutomationPeer : TabViewAutomationPeerT<TabViewAutomationPeer, FrameworkElementAutomationPeer,
        Automation::Provider::ISelectionProvider>
    {
        explicit TabViewAutomationPeer(Controls::TabView const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const& pattern) override;
        bool CanSelectMultiple();
        bool IsSelectionRequired();
        com_array<Provider> GetSelection();
    };
}
