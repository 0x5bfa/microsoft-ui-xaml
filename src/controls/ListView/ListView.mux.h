// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ListView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ListView : generated::ListViewT<ListView>
    {
        Peer OnCreateAutomationPeer() override
        {
            return Automation::Peers::ListViewAutomationPeer(self().as<Controls::ListView>());
        }
        bool IsItemItsOwnContainerOverride(Object const& item) override { return !!item.try_as<Controls::ListViewItem>(); }
        Container GetContainerForItemOverride() override { return Controls::ListViewItem{}; }
    };
}
