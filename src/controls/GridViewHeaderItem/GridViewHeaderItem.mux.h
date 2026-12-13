// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.GridViewHeaderItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct GridViewHeaderItem : generated::GridViewHeaderItemT<GridViewHeaderItem>
    {
        Peer OnCreateAutomationPeer() override
        {
            return Automation::Peers::GridViewHeaderItemAutomationPeer(self().as<Controls::GridViewHeaderItem>());
        }
    };
}
