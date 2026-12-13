// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Xaml::Thickness StackPanel::inset()
    {
        auto p = Padding(), b = BorderThickness();
        return { p.Left + b.Left, p.Top + b.Top, p.Right + b.Right, p.Bottom + b.Bottom };
    }

    StackPanel::Size StackPanel::MeasureOverride(Size const& available)
    {
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        auto pad = inset();
        float w = float(pad.Left + pad.Right), h = float(pad.Top + pad.Bottom);
        Size limit{ vertical ? std::max(0.f, available.Width - w) : INFINITY,
            vertical ? INFINITY : std::max(0.f, available.Height - h) };
        float length{}, breadth{}, gap{};
        for (auto const& child : children())
        {
            child.Measure(limit);
            if (child.Visibility() == Xaml::Visibility::Collapsed) continue;
            auto desired = child.DesiredSize();
            length += gap + (vertical ? desired.Height : desired.Width);
            breadth = std::max(breadth, vertical ? desired.Width : desired.Height);
            gap = float(Spacing());
        }
        return { w + (vertical ? breadth : length), h + (vertical ? length : breadth) };
    }

    StackPanel::Size StackPanel::ArrangeOverride(Size const& size)
    {
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        auto p = inset();
        float x = float(p.Left), y = float(p.Top), gap{};
        auto w = std::max(0.f, size.Width - float(p.Left + p.Right));
        auto h = std::max(0.f, size.Height - float(p.Top + p.Bottom));
        for (auto const& child : children())
        {
            if (child.Visibility() == Xaml::Visibility::Collapsed) { child.Arrange({}); continue; }
            auto desired = child.DesiredSize();
            if (vertical)
            {
                child.Arrange({ x, y + gap, w, desired.Height });
                y += gap + desired.Height;
            }
            else
            {
                child.Arrange({ x + gap, y, desired.Width, h });
                x += gap + desired.Width;
            }
            gap = float(Spacing());
        }
        return size;
    }
}
