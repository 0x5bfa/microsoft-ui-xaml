// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ComboBoxItemDataAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ComboBoxItemDataAutomationPeer : generated::ComboBoxItemDataAutomationPeerT<ComboBoxItemDataAutomationPeer>
    {
        ComboBoxItemDataAutomationPeer(Object const& item, Peers::ComboBoxAutomationPeer const& parent)
        {
            initialize_item(item, parent);
        }
        hstring GetClassNameCore() override { return L"ComboBoxItem"; }
        Type GetAutomationControlTypeCore() override { return Type::ListItem; }
        bool IsOffscreenCore() override;
        Rect GetBoundingRectangleCore() override;
        collections::IVector<Peer> GetChildrenCore() override;
        void ScrollIntoView();
        void Realize() override { ScrollIntoView(); }
        void Select() override;
        void AddToSelection() override;
    private:
        Controls::ComboBox closed_parent();
    };
}
