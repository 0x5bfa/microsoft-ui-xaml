// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.LoopingSelectorItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct LoopingSelectorItem : generated::LoopingSelectorItemT<LoopingSelectorItem>
    {
        Peer OnCreateAutomationPeer() override;
        int32_t index{ -1 };
    };
}
