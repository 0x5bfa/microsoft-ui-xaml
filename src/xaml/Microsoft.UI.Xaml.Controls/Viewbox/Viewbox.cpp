// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Viewbox/Viewbox.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::Border Viewbox::container()
    {
        if (auto existing = hostBorder.get()) return existing;
        Controls::Border border;
        border.RenderTransform(Media::ScaleTransform{});
        hostBorder.set(border);
        adopt(border);
        return border;
    }

    Viewbox::Visuals Viewbox::children() { return { container() }; }
    Viewbox::Visual Viewbox::Child() { return container().Child(); }
    void Viewbox::Child(Visual const& value) { container().Child(value); }

    Viewbox::Size Viewbox::scale_factor(Size available, Size content)
    {
        auto stretch = Stretch();
        bool width = std::isfinite(available.Width), height = std::isfinite(available.Height);
        if (stretch == Media::Stretch::None || (!width && !height)) return { 1, 1 };

        float x = content.Width > 0 ? available.Width / content.Width : 0;
        float y = content.Height > 0 ? available.Height / content.Height : 0;
        if (!width) x = y;
        else if (!height) y = x;
        else if (stretch == Media::Stretch::Uniform) x = y = std::min(x, y);
        else if (stretch == Media::Stretch::UniformToFill) x = y = std::max(x, y);

        switch (StretchDirection())
        {
        case Controls::StretchDirection::UpOnly: return { std::max(1.f, x), std::max(1.f, y) };
        case Controls::StretchDirection::DownOnly: return { std::min(1.f, x), std::min(1.f, y) };
        default: return { x, y };
        }
    }

    Viewbox::Size Viewbox::MeasureOverride(Size const& available)
    {
        auto border = container();
        border.Measure({ INFINITY, INFINITY });
        auto content = border.DesiredSize();
        auto factor = scale_factor(available, content);
        return { content.Width * factor.Width, content.Height * factor.Height };
    }

    Viewbox::Size Viewbox::ArrangeOverride(Size const& size)
    {
        auto border = container();
        auto content = border.DesiredSize();
        auto factor = scale_factor(size, content);
        auto transform = border.RenderTransform().as<Media::ScaleTransform>();
        transform.ScaleX(factor.Width);
        transform.ScaleY(factor.Height);
        border.Arrange({ 0, 0, content.Width, content.Height });
        return { content.Width * factor.Width, content.Height * factor.Height };
    }

    Media::Stretch Viewbox::DefaultStretch() { return Media::Stretch::Uniform; }

    Controls::StretchDirection Viewbox::DefaultStretchDirection() { return Controls::StretchDirection::Both; }
}
