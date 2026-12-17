// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/RepeaterAutomationPeer/RepeaterAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    collections::IVector<AutomationPeer::Peer> RepeaterAutomationPeer::GetChildrenCore()
    {
        auto result = single_threaded_vector<Peer>();
        auto repeater = Owner().try_as<Controls::ItemsRepeater>();
        if (!repeater) return result;

        // A template root without a peer can contribute several descendant peers.
        // Preserve their relative order, excluding elements kept for removal animations.
        std::vector<std::pair<int32_t, Peer>> realized;
        for (auto const& childPeer : FrameworkElementAutomationPeer::GetChildrenCore())
        {
            auto child = childPeer.try_as<Peers::FrameworkElementAutomationPeer>();
            if (!child) continue;
            for (auto element = child.Owner(); element;)
            {
                auto parent = Xaml::implementation::UIElement::node(element).visual_parent();
                if (parent == repeater)
                {
                    auto index = repeater.GetElementIndex(element);
                    if (index >= 0) realized.emplace_back(index, childPeer);
                    break;
                }
                element = parent;
            }
        }
        std::stable_sort(realized.begin(), realized.end(),
            [](auto const& a, auto const& b) { return a.first < b.first; });
        for (auto const& entry : realized) result.Append(entry.second);
        return result;
    }

    RepeaterAutomationPeer::RepeaterAutomationPeer(Controls::ItemsRepeater const& value) { owner = value; }

    RepeaterAutomationPeer::Type RepeaterAutomationPeer::GetAutomationControlTypeCore() { return Type::Group; }
}
