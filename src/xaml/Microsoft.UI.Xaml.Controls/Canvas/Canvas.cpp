// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Canvas/Canvas.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Canvas::Size Canvas::MeasureOverride(Size const&)
    {
        for (auto& child : children()) child.Measure({ INFINITY, INFINITY });
        return {};
    }

    Canvas::Size Canvas::ArrangeOverride(Size const& available)
    {
        for (auto& child : children())
        {
            auto size = child.DesiredSize();
            auto left = GetLeft(child), top = GetTop(child);
            child.Arrange({ std::isnan(left) ? 0.f : float(left), std::isnan(top) ? 0.f : float(top), size.Width, size.Height });
        }
        return available;
    }

    double Canvas::DefaultLeft() { return NAN; }

    double Canvas::DefaultTop() { return NAN; }
}
