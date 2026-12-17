// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Shapes.Rectangle.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    struct Rectangle : generated::RectangleT<Rectangle>
    {
        bool uses_layout_size() const override;
        Outline outline(Size size, Subscriptions&) override;
    };
}
