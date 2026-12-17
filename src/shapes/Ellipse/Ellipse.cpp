// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Shapes.Ellipse.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    bool Ellipse::uses_layout_size() const { return true; }

    Ellipse::Outline Ellipse::outline(Size size, Subscriptions&)
    {
            auto r = outline_rect(size, false);
            auto rx = r.Width / 2, ry = r.Height / 2;
            return mux::runtime::geometry::ellipse({ r.X + rx, r.Y + ry }, rx, ry);
        }
}
