// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.FlipViewAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    FlipViewAutomationPeer::FlipViewAutomationPeer(Controls::FlipView const& value) { owner = value; }

    hstring FlipViewAutomationPeer::GetClassNameCore() { return L"FlipView"; }

    FlipViewAutomationPeer::Type FlipViewAutomationPeer::GetAutomationControlTypeCore() { return Type::FlipView; }

    collections::IVector<FlipViewAutomationPeer::Peer> FlipViewAutomationPeer::GetChildrenCore()
    {
            // Restrict Narrator navigation to the visible page and its navigation buttons.
            auto result = single_threaded_vector<Peer>();
            auto view = Owner().try_as<Controls::FlipView>();
            if (view && view.SelectedItem())
            {
                auto source = get_self<Controls::implementation::FlipView>(view);
                for (bool next : { false, true })
                    if (auto button = source->navigation_button(next))
                        if (auto child = CreatePeerForElement(button)) result.Append(child);
                if (auto selected = CreateItemAutomationPeer(view.SelectedItem())) result.Append(selected);
            }
            return result;
        }

    Peers::ItemAutomationPeer FlipViewAutomationPeer::OnCreateItemAutomationPeer(Object const& item)
    {
            return Peers::FlipViewItemDataAutomationPeer(item, get_strong().as<Peers::FlipViewAutomationPeer>());
        }
}
