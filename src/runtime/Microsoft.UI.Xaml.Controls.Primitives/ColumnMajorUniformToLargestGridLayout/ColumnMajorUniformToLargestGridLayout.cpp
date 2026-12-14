// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/LayoutContext/LayoutContext.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ColumnMajorUniformToLargestGridLayout/ColumnMajorUniformToLargestGridLayout.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using ColumnLayout = ColumnMajorUniformToLargestGridLayout;
    using GridMetrics = winrt::Windows::Foundation::Numerics::float3;

    void ColumnLayout::ValidateGreaterThanZero(int32_t value)
    {
        if (value <= 0) throw hresult_invalid_argument();
    }

    int32_t ColumnLayout::columns(int32_t count, float width, float available)
    {
        int32_t requested = std::max(1, std::min(MaxColumns(), count));
        double extra = width + ColumnSpacing();
        if (extra < std::numeric_limits<float>::epsilon()) return requested;
        auto fit = 1. + std::max(0., std::floor((available - width) / extra));
        return static_cast<int32_t>(std::min<double>(requested, fit));
    }

    ColumnLayout::Size ColumnLayout::MeasureOverride(TypedContext const& context, Size const& available)
    {
        auto children = context.Children();
        Size largest{};
        for (auto const& element : children)
        {
            element.Measure(available);
            auto size = element.DesiredSize();
            largest.Width = std::max(largest.Width, size.Width);
            largest.Height = std::max(largest.Height, size.Height);
        }
        auto count = static_cast<int32_t>(children.Size());
        auto cols = columns(count, largest.Width, available.Width);
        // One layout instance can serve more than one ItemsRepeater.
        context.LayoutState(box_value(GridMetrics{ largest.Width, largest.Height, static_cast<float>(cols) }));
        if (!count) return {};
        auto rows = 1 + (count - 1) / cols;
        return { static_cast<float>(double(largest.Width) * cols + ColumnSpacing() * (cols - 1)),
            static_cast<float>(double(largest.Height) * rows + RowSpacing() * (rows - 1)) };
    }

    ColumnLayout::Size ColumnLayout::ArrangeOverride(TypedContext const& context, Size const& finalSize)
    {
        auto children = context.Children();
        auto metrics = unbox_value_or<GridMetrics>(context.LayoutState(), GridMetrics{ 0.f, 0.f, 1.f });
        auto count = static_cast<int32_t>(children.Size());
        auto cols = std::max(1, static_cast<int32_t>(metrics.z));
        auto rows = count / cols;
        auto extra = count % cols;
        uint32_t index = 0;
        // Put the remainder into the first columns, one extra child in each.
        for (int32_t col = 0; col < cols; ++col)
        {
            for (int32_t row = 0; row < rows + (col < extra); ++row)
            {
                auto child = children.GetAt(index++);
                auto size = child.DesiredSize();
                child.Arrange({ static_cast<float>(col * (metrics.x + ColumnSpacing())),
                    static_cast<float>(row * (metrics.y + RowSpacing())), size.Width, size.Height });
            }
        }
        if (arranged)
        {
            auto state = get_self<Controls::implementation::LayoutContext>(context.as<Controls::LayoutContext>());
            if (auto repeater = state->repeater.get()) arranged(repeater, rows, count ? cols : 0, extra);
        }
        return finalSize;
    }
}
