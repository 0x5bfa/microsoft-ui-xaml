// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.GridView.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    GridView::Peer GridView::OnCreateAutomationPeer()
    {
            return Automation::Peers::GridViewAutomationPeer(self().as<Controls::GridView>());
        }

    bool GridView::IsItemItsOwnContainerOverride(Object const& item) { return !!item.try_as<Controls::GridViewItem>(); }

    GridView::Container GridView::GetContainerForItemOverride() { return Controls::GridViewItem{}; }

    GridView::HeaderRow GridView::new_header() { return Controls::GridViewHeaderItem{}; }

    Controls::Panel GridView::new_panel()
    {
            Controls::ItemsWrapGrid grid;
            grid.Orientation(Controls::Orientation::Horizontal);
            return grid;
        }
}
