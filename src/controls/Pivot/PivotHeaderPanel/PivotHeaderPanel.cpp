// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PICKERPANELS)
    PivotHeaderPanel::Size PivotHeaderPanel::MeasureOverride(Size const& available)
    {
        Size result{};
        for (auto const& child : children())
        {
            child.Measure({ INFINITY, available.Height });
            auto size = child.DesiredSize();
            result.Width += size.Width;
            result.Height = std::max(result.Height, size.Height);
        }
        return result;
    }

    PivotHeaderPanel::Size PivotHeaderPanel::ArrangeOverride(Size const& available)
    {
        float x{};
        for (auto const& child : children())
        {
            auto width = child.DesiredSize().Width;
            child.Arrange({ x, 0, width, available.Height });
            x += width;
        }
        return available;
    }
#else
#include "Controls.Primitives.PivotHeaderPanel.factory.g.inl"
#endif
