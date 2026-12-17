// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.ListBoxItemDataAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ListBoxItemDataAutomationPeer::ListBoxItemDataAutomationPeer(Object const& item, Peers::ListBoxAutomationPeer const& parent)
    {
            initialize_item(item, parent);
        }

    hstring ListBoxItemDataAutomationPeer::GetClassNameCore() { return L"ListBoxItem"; }

    ListBoxItemDataAutomationPeer::Type ListBoxItemDataAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }

    void ListBoxItemDataAutomationPeer::ScrollIntoView() { scroll_into_view(); }

    void ListBoxItemDataAutomationPeer::Realize() { ScrollIntoView(); }
}
