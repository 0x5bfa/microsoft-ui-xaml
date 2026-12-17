// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.FlipViewItemDataAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    FlipViewItemDataAutomationPeer::FlipViewItemDataAutomationPeer(Object const& item, Peers::FlipViewAutomationPeer const& parent)
    {
            initialize_item(item, parent);
        }

    hstring FlipViewItemDataAutomationPeer::GetClassNameCore() { return L"FlipViewItem"; }

    FlipViewItemDataAutomationPeer::Type FlipViewItemDataAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }

    void FlipViewItemDataAutomationPeer::ScrollIntoView() { Select(); }

    void FlipViewItemDataAutomationPeer::Realize() { ScrollIntoView(); }
}
