// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_NAVIGATIONVIEW)
    AutomationPeer::Object NavigationViewAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::Selection && Owner()) return make<Selection>(Owner().as<Controls::NavigationView>());
        return nullptr;
    }
#else
#include "Automation.Peers.NavigationViewAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    NavigationViewAutomationPeer::NavigationViewAutomationPeer(Controls::NavigationView const& value) { owner = value; }

    NavigationViewAutomationPeer::Type NavigationViewAutomationPeer::GetAutomationControlTypeCore() { return Type::Pane; }
}
#endif
