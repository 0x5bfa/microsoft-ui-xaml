// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ListViewItemDataAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListViewItemDataAutomationPeer : generated::ListViewItemDataAutomationPeerT<ListViewItemDataAutomationPeer>
    {
        ListViewItemDataAutomationPeer(Object const& item, Peers::ListViewBaseAutomationPeer const& parent)
        {
            initialize_item(item, parent);
        }
        hstring GetClassNameCore() override { return L"ListViewItem"; }
        Type GetAutomationControlTypeCore() override { return Type::ListItem; }
        Object GetPatternCore(Pattern const&) override;
        void ScrollIntoView()
        {
            auto parent = ItemsControlAutomationPeer();
            if (!parent || !parent.Owner()) throw hresult_error(HRESULT(0x80040201));
            auto view = parent.Owner().as<Controls::ListViewBase>();
            view.ScrollIntoView(Item());
            view.UpdateLayout();
            attach(view.ContainerFromItem(Item()).try_as<Xaml::UIElement>());
        }
        void Realize() override { ScrollIntoView(); }
    };
}
