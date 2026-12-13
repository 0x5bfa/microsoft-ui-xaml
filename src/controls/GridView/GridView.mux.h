// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.GridView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct GridView : generated::GridViewT<GridView>
    {
        Peer OnCreateAutomationPeer() override
        {
            return Automation::Peers::GridViewAutomationPeer(self().as<Controls::GridView>());
        }
        bool IsItemItsOwnContainerOverride(Object const& item) override { return !!item.try_as<Controls::GridViewItem>(); }
        Container GetContainerForItemOverride() override { return Controls::GridViewItem{}; }
        HeaderRow new_header() override { return Controls::GridViewHeaderItem{}; }
        Controls::Panel new_panel() override
        {
            Controls::ItemsWrapGrid grid;
            grid.Orientation(Controls::Orientation::Horizontal);
            return grid;
        }
    };
}
