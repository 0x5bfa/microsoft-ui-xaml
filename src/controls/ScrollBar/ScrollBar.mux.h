// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ScrollBar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ScrollBar : generated::ScrollBarT<ScrollBar>
    {
        static Controls::Orientation DefaultOrientation() { return Controls::Orientation::Vertical; }
    };
}
