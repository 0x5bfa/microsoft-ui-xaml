// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.GridView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct GridView : generated::GridViewT<GridView>
    {
        Peer OnCreateAutomationPeer() override;
        bool IsItemItsOwnContainerOverride(Object const& item) override;
        Container GetContainerForItemOverride() override;
        HeaderRow new_header() override;
        Controls::Panel new_panel() override;
    };
}
