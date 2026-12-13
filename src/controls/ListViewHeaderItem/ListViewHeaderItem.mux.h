// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ListViewHeaderItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ListViewHeaderItem : generated::ListViewHeaderItemT<ListViewHeaderItem>
    {
        Peer OnCreateAutomationPeer() override
        {
            return Automation::Peers::ListViewHeaderItemAutomationPeer(self().as<Controls::ListViewHeaderItem>());
        }
    };
}
