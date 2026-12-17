// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SLIDERTEMPLATE)
    void TickBar::paint(Surface& surface, Rect const& rect, double opacity)
    {
        Controls::Slider slider{ nullptr };
        for (auto parent = visual_parent(); parent && !slider; parent = node(parent).visual_parent())
            slider = parent.try_as<Controls::Slider>();
        if (!slider || !Fill()) return;
        auto frequency = slider.TickFrequency();
        auto range = slider.Maximum() - slider.Minimum();
        if (!(frequency > 0.) || !(range > 0.)) return;
        auto thumb = get_self<Controls::implementation::Slider>(slider)->thumb_length();
        bool vertical = slider.Orientation() == Controls::Orientation::Vertical;
        bool reversed = slider.IsDirectionReversed() != (vertical || slider.FlowDirection() == Xaml::FlowDirection::RightToLeft);
        double length = vertical ? rect.Height : rect.Width;
        double travel = std::max(0., length - thumb);
        double pixel = 1. / std::max(.01f, layoutScale);
        double start = std::max(0., (thumb - pixel) * .5);
        // Preserve the logical tick positions, skipping the smallest multiple that reaches 20 DIPs.
        double gap = std::max(1., travel * frequency / range);
        double stride = std::ceil(20. / gap);
        double count = std::min(std::floor(range / frequency / stride), std::floor(travel / (gap * stride)));
        for (double index = 0; index <= count; ++index)
        {
            auto offset = start + index * gap * stride;
            auto pos = static_cast<float>(std::round((reversed ? length - pixel - offset : offset) / pixel) * pixel);
            auto width = static_cast<float>(pixel);
            surface.fill(vertical ? Rect{ rect.X, rect.Y + pos, rect.Width, width } :
                Rect{ rect.X + pos, rect.Y, width, rect.Height }, Fill(), opacity);
        }
    }
#else
#include "Controls.Primitives.TickBar.factory.g.inl"
#endif
