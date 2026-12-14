// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.TabViewAutomationPeer.g.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct TabViewAutomationPeer : TabViewAutomationPeerT<TabViewAutomationPeer, FrameworkElementAutomationPeer,
        Automation::Provider::ISelectionProvider>
    {
        explicit TabViewAutomationPeer(Controls::TabView const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"Microsoft.UI.Xaml.Controls.TabView"; }
        Type GetAutomationControlTypeCore() override { return Type::Tab; }
        Object GetPatternCore(Pattern const& pattern) override
        {
            if (pattern == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }
        bool CanSelectMultiple() { return false; }
        bool IsSelectionRequired() { return true; }
        com_array<Provider> GetSelection()
        {
            if (auto view = Owner().try_as<Controls::TabView>())
                if (auto item = view.ContainerFromIndex(view.SelectedIndex()).try_as<Controls::TabViewItem>())
                    if (auto peer = CreatePeerForElement(item)) return { ProviderFromPeer(peer) };
            return {};
        }
    };
}
