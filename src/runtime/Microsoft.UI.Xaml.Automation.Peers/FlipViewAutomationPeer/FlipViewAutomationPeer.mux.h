// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/FlipView/FlipView.mux.h"
#include "Automation.Peers.FlipViewAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct FlipViewAutomationPeer : generated::FlipViewAutomationPeerT<FlipViewAutomationPeer>
    {
        explicit FlipViewAutomationPeer(Controls::FlipView const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"FlipView"; }
        Type GetAutomationControlTypeCore() override { return Type::FlipView; }
        collections::IVector<Peer> GetChildrenCore() override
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
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const& item) override
        {
            return Peers::FlipViewItemDataAutomationPeer(item, get_strong().as<Peers::FlipViewAutomationPeer>());
        }
    };
}
