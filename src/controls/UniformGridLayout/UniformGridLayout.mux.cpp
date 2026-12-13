// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/UniformGridLayout/UniformGridLayout.mux.h"
#include "controls/VirtualizingLayoutContext/VirtualizingLayoutContext.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    UniformGridLayout::Size UniformGridLayout::MeasureOverride(TypedContext const& context, Size const& available)
    {
        auto count = context.ItemCount();
        auto& state = get_self<VirtualizingLayoutContext>(context)->measured;
        state = {};
        if (!count) return {};
        auto horizontal = Orientation() == Controls::Orientation::Horizontal;
        float width = float(MinItemWidth()), height = float(MinItemHeight());
        if (width <= 0 || height <= 0)
        {
            auto first = context.GetOrCreateElementAt(0);
            first.Measure(available);
            if (width <= 0) width = first.DesiredSize().Width;
            if (height <= 0) height = first.DesiredSize().Height;
        }
        auto availableLine = horizontal ? available.Width : available.Height;
        auto lineGap = float(horizontal ? MinColumnSpacing() : MinRowSpacing());
        auto rowGap = float(horizontal ? MinRowSpacing() : MinColumnSpacing());
        auto& breadth = horizontal ? width : height;
        auto& depth = horizontal ? height : width;
        auto limit = MaximumRowsOrColumns() <= 0 ? count : std::min(count, MaximumRowsOrColumns());
        auto capacity = (availableLine + lineGap) / std::max(1.f, breadth + lineGap);
        auto columns = int32_t(std::clamp(double(capacity), 1., double(limit)));
        if (std::isfinite(availableLine) && ItemsStretch() != UniformGridLayoutItemsStretch::None)
        {
            auto stretched = std::max(breadth, (availableLine - (columns - 1) * lineGap) / columns);
            if (ItemsStretch() == UniformGridLayoutItemsStretch::Uniform && breadth > 0) depth *= stretched / breadth;
            breadth = stretched;
        }
        auto rows = (count - 1) / columns + 1;
        auto window = context.RealizationRect();
        float offset = horizontal ? window.Y : window.X;
        float length = horizontal ? window.Height : window.Width;
        auto stride = std::max(1.f, depth + rowGap);
        auto firstRow = int32_t(std::clamp(std::floor(double(offset) / stride), 0., double(rows - 1)));
        auto lastRow = int32_t(std::clamp(std::ceil(double(offset + length) / stride), double(firstRow + 1), double(rows)));
        state.first = firstRow * columns;
        state.end = lastRow == rows ? count : lastRow * columns;
        state.columns = columns;
        state.width = width;
        state.height = height;
        for (auto i = state.first; i < state.end; ++i) context.GetOrCreateElementAt(i).Measure({ width, height });
        float across = breadth * columns + lineGap * (columns - 1);
        float along = depth * rows + rowGap * (rows - 1);
        return horizontal ? Size{ across, along } : Size{ along, across };
    }

    UniformGridLayout::Size UniformGridLayout::ArrangeOverride(TypedContext const& context, Size const& finalSize)
    {
        using Justify = UniformGridLayoutItemsJustification;
        auto horizontal = Orientation() == Controls::Orientation::Horizontal;
        auto state = get_self<VirtualizingLayoutContext>(context)->measured;
        auto cols = state.columns;
        auto breadth = horizontal ? state.width : state.height;
        auto lineGap = float(horizontal ? MinColumnSpacing() : MinRowSpacing());
        auto rowGap = float(horizontal ? MinRowSpacing() : MinColumnSpacing());
        float free = std::max(0.f, (horizontal ? finalSize.Width : finalSize.Height) -
            cols * breadth - (cols - 1) * lineGap);
        float offset{};
        switch (ItemsJustification())
        {
        case Justify::Center: offset = free / 2; break;
        case Justify::End: offset = free; break;
        case Justify::SpaceBetween: if (cols > 1) lineGap += free / (cols - 1); break;
        case Justify::SpaceAround: offset = free / (2 * cols); lineGap += 2 * offset; break;
        case Justify::SpaceEvenly: offset = free / (cols + 1); lineGap += offset; break;
        default: break;
        }
        for (auto i = state.first; i < state.end && i < context.ItemCount(); ++i)
        {
            auto across = offset + (i % cols) * (breadth + lineGap);
            auto along = (i / cols) * ((horizontal ? state.height : state.width) + rowGap);
            context.GetOrCreateElementAt(i).Arrange({ horizontal ? across : along,
                horizontal ? along : across, state.width, state.height });
        }
        return finalSize;
    }
}
