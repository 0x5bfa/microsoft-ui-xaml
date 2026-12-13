// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.TickBar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct TickBar : generated::TickBarT<TickBar>
    {
        void paint(Surface&, Rect const&, double) override;
    };
}
