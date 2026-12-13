// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/StackLayout/StackLayout.mux.h"
#include "controls/VirtualizingLayoutContext/VirtualizingLayoutContext.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    StackLayout::Size StackLayout::MeasureOverride(TypedContext const& context, Size const& available)
    {
        auto count = context.ItemCount();
        auto& state = get_self<VirtualizingLayoutContext>(context)->measured;
        if (!count) { state = {}; return {}; }
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        auto window = context.RealizationRect();
        auto offset = vertical ? window.Y : window.X;
        auto length = vertical ? window.Height : window.Width;
#ifdef MUX_PRERELEASE
        if (!IsVirtualizationEnabled()) length = INFINITY;
#endif
        auto spacing = float(Spacing());
        Size limit = vertical ? Size{ available.Width, INFINITY } : Size{ INFINITY, available.Height };
        auto measure = [&](int32_t index)
        {
            auto element = context.GetOrCreateElementAt(index);
            element.Measure(limit);
            return element.DesiredSize();
        };
        if (state.average <= 0 && std::isfinite(length))
        {
            auto sample = measure(0);
            state.average = vertical ? sample.Height : sample.Width;
        }
        auto stride = std::max(1.f, state.average + spacing);
        auto first = std::isfinite(length) ?
            int32_t(std::clamp(std::floor(double(offset) / stride), 0., double(count - 1))) : 0;
        auto anchor = context.RecommendedAnchorIndex();
        if (anchor >= 0 && anchor < count && (anchor < first || (anchor - first) * stride > length)) first = anchor;
        float total{}, breadth{};
        int32_t end = first;
        float target = std::max(0.f, offset - first * stride) + length;
        for (; end < count && (end == first || total < target); ++end)
        {
            auto size = measure(end);
            total += (vertical ? size.Height : size.Width) + spacing;
            breadth = std::max(breadth, vertical ? size.Width : size.Height);
        }
        state.first = first;
        state.end = end;
        state.average = std::max(0.f, total / (end - first) - spacing);
        state.start = first * (state.average + spacing);
        auto extent = std::max(0.f, (state.average + spacing) * count - spacing);
        return vertical ? Size{ breadth, extent } : Size{ extent, breadth };
    }

    StackLayout::Size StackLayout::ArrangeOverride(TypedContext const& context, Size const& finalSize)
    {
        auto state = get_self<VirtualizingLayoutContext>(context)->measured;
        auto position = state.start;
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        for (int32_t i = state.first; i < state.end && i < context.ItemCount(); ++i)
        {
            auto child = context.GetOrCreateElementAt(i);
            auto size = child.DesiredSize();
            if (vertical) child.Arrange({ 0, position, finalSize.Width, size.Height });
            else child.Arrange({ position, 0, size.Width, finalSize.Height });
            position += (vertical ? size.Height : size.Width) + float(Spacing());
        }
        return finalSize;
    }
}
