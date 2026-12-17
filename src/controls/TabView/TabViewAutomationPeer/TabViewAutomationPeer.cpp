// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.TabViewAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    TabViewAutomationPeer::TabViewAutomationPeer(Controls::TabView const& value) { owner = value; }

    hstring TabViewAutomationPeer::GetClassNameCore() { return L"Microsoft.UI.Xaml.Controls.TabView"; }

    TabViewAutomationPeer::Type TabViewAutomationPeer::GetAutomationControlTypeCore() { return Type::Tab; }

    TabViewAutomationPeer::Object TabViewAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            if (pattern == Pattern::Selection) return get_strong().as<Automation::Provider::ISelectionProvider>();
            return FrameworkElementAutomationPeer::GetPatternCore(pattern);
        }

    bool TabViewAutomationPeer::CanSelectMultiple() { return false; }

    bool TabViewAutomationPeer::IsSelectionRequired() { return true; }

    com_array<TabViewAutomationPeer::Provider> TabViewAutomationPeer::GetSelection()
    {
            if (auto view = Owner().try_as<Controls::TabView>())
                if (auto item = view.ContainerFromIndex(view.SelectedIndex()).try_as<Controls::TabViewItem>())
                    if (auto peer = CreatePeerForElement(item)) return { ProviderFromPeer(peer) };
            return {};
        }
}
