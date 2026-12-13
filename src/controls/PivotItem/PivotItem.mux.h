// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.PivotItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PivotItem : generated::PivotItemT<PivotItem>
    {
        Peer OnCreateAutomationPeer() override;
        void replaced(Property const&, Object const&, Object const&) override;
    };
}
