// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/Resources/Strings.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AutomationPeerAnnotation/AutomationPeerAnnotation.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Provider/IRawElementProviderSimple/IRawElementProviderSimple.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "xaml/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    using Node = Xaml::implementation::UIElement;
    using AP = Automation::AutomationProperties;
    using Peer = Peers::AutomationPeer;
    using Direction = Peers::AutomationNavigationDirection;
    using Point = winrt::Windows::Foundation::Point;

    static Peer nearest(Xaml::UIElement element)
    {
        while (element)
        {
            if (auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(element)) return peer;
            element = Node::node(element).visual_parent();
        }
        return nullptr;
    }

    static void append_children(Xaml::UIElement const& element, collections::IVector<Peer> const& peers)
    {
        for (auto& child : Node::node(element).children())
        {
            if (auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(child)) peers.Append(peer);
            else append_children(child, peers);
        }
    }

    static collections::IIterable<Peer> related(collections::IVector<Xaml::DependencyObject> const& targets)
    {
        auto result = single_threaded_vector<Peer>();
        for (auto const& item : targets)
            if (auto element = item.try_as<Xaml::UIElement>())
                if (auto peer = FrameworkElementAutomationPeer::CreatePeerForElement(element)) result.Append(peer);
        return result;
    }


#define WINUI_XAML_AUTOMATION
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.cpp"
#undef WINUI_XAML_AUTOMATION

#define WINUI_XAML_AUTOMATION
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/AutomationPeer/AutomationPeer.cpp"
#undef WINUI_XAML_AUTOMATION
}
