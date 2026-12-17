// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_AUTOMATION)
    Peers::AutomationPeer FrameworkElementAutomationPeer::FromElement(Xaml::UIElement const& value)
    {
        if (!value) throw hresult_invalid_argument();
        return Node::node(value).peer.get();
    }

    Peers::AutomationPeer FrameworkElementAutomationPeer::CreatePeerForElement(Xaml::UIElement const& value)
    {
        if (auto peer = FromElement(value)) return peer;
        auto& node = Node::node(value);
        auto result = node.create_peer();
        node.peer.set(result);
        return result;
    }
#else
#include "Automation.Peers.FrameworkElementAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    FrameworkElementAutomationPeer::FrameworkElementAutomationPeer(Xaml::FrameworkElement const& value) { owner = value; }

    Xaml::UIElement FrameworkElementAutomationPeer::Owner() { return owner.get(); }
}
#endif
