// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ListBoxItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ListBoxItem : generated::ListBoxItemT<ListBoxItem>
    {
        Peer OnCreateAutomationPeer() override
        {
            return Automation::Peers::ListBoxItemAutomationPeer(self().as<Controls::ListBoxItem>());
        }
    };
}
