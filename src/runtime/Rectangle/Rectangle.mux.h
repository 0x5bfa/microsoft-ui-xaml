// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Shapes.Rectangle.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    struct Rectangle : generated::RectangleT<Rectangle>
    {
        void paint(Surface& surface, Rect const& rect, double opacity) override
        {
            auto stroke = Stroke();
            double t = stroke ? std::max(0., StrokeThickness()) : 0.;
            double radius = std::max(0., std::min(RadiusX(), RadiusY()));
            surface.box(rect, Fill(), stroke, Xaml::Thickness{ t, t, t, t }, opacity,
                Xaml::CornerRadius{ radius, radius, radius, radius }, Controls::BackgroundSizing::OuterBorderEdge);
        }
    };
}
