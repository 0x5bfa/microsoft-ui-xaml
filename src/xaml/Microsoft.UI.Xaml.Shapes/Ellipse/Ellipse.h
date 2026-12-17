// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Shapes.Ellipse.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    struct Ellipse : generated::EllipseT<Ellipse>
    {
        bool uses_layout_size() const override { return true; }
        Outline outline(Size size, Subscriptions&) override
        {
            auto r = outline_rect(size, false);
            auto rx = r.Width / 2, ry = r.Height / 2;
            return mux::runtime::geometry::ellipse({ r.X + rx, r.Y + ry }, rx, ry);
        }
    };
}
