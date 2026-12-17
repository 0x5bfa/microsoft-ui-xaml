// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.FlipViewItemDataAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct FlipViewItemDataAutomationPeer : generated::FlipViewItemDataAutomationPeerT<FlipViewItemDataAutomationPeer>
    {
        FlipViewItemDataAutomationPeer(Object const& item, Peers::FlipViewAutomationPeer const& parent)
        {
            initialize_item(item, parent);
        }
        hstring GetClassNameCore() override { return L"FlipViewItem"; }
        Type GetAutomationControlTypeCore() override { return Type::ListItem; }
        void ScrollIntoView() { Select(); }
        void Realize() override { ScrollIntoView(); }
    };
}
