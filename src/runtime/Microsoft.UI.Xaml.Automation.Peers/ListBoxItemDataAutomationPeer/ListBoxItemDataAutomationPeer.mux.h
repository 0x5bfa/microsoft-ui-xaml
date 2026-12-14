// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ListBoxItemDataAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListBoxItemDataAutomationPeer : generated::ListBoxItemDataAutomationPeerT<ListBoxItemDataAutomationPeer>
    {
        ListBoxItemDataAutomationPeer(Object const& item, Peers::ListBoxAutomationPeer const& parent)
        {
            initialize_item(item, parent);
        }
        hstring GetClassNameCore() override { return L"ListBoxItem"; }
        Type GetAutomationControlTypeCore() override { return Type::ListItem; }
        void ScrollIntoView() { scroll_into_view(); }
        void Realize() override { ScrollIntoView(); }
    };
}
