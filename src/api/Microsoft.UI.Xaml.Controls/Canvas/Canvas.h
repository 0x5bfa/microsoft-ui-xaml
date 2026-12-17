// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Canvas.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Canvas : generated::CanvasT<Canvas>
    {
        static double DefaultLeft() { return NAN; }
        static double DefaultTop() { return NAN; }
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
    };
}
