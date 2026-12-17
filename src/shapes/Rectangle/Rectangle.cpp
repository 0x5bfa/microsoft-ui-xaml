// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Shapes.Rectangle.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Shapes::implementation
{
    bool Rectangle::uses_layout_size() const { return true; }

    Rectangle::Outline Rectangle::outline(Size size, Subscriptions&)
    {
            return mux::runtime::geometry::rectangle(outline_rect(size, true), float(RadiusX()), float(RadiusY()));
        }
}
