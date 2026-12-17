// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Shapes.Ellipse.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    struct Ellipse : generated::EllipseT<Ellipse>
    {
        bool uses_layout_size() const override;
        Outline outline(Size size, Subscriptions&) override;
    };
}
