// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_MENUBAR)
    collections::IVector<AutomationPeer::Peer> MenuBarAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        if (auto bar = Owner().try_as<Controls::MenuBar>())
            for (auto const& item : bar.Items())
                if (item.Visibility() == Xaml::Visibility::Visible)
                    if (auto child = FrameworkElementAutomationPeer::CreatePeerForElement(item))
                    {
                        child.SetParent(get_strong().as<Peer>());
                        result.Append(child);
                    }
        return result;
    }
#else
#include "Automation.Peers.MenuBarAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    MenuBarAutomationPeer::MenuBarAutomationPeer(Controls::MenuBar const& value) { owner = value; }

    MenuBarAutomationPeer::Type MenuBarAutomationPeer::GetAutomationControlTypeCore() { return Type::MenuBar; }
}
#endif
