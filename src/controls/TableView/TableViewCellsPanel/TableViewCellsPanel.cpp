// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_COLUMNS)
    TableViewCellsPanel::Size TableViewCellsPanel::MeasureOverride(Size const& available)
    {
        Size result{};
        for (auto const& child : children())
        {
            child.Measure({ INFINITY, available.Height });
            result.Width += child.DesiredSize().Width;
            result.Height = std::max(result.Height, child.DesiredSize().Height);
        }
        return result;
    }

    TableViewCellsPanel::Size TableViewCellsPanel::ArrangeOverride(Size const& size)
    {
        bool rtl = FlowDirection() == Xaml::FlowDirection::RightToLeft;
        float x = rtl ? size.Width : 0;
        for (auto const& child : children())
        {
            auto width = child.DesiredSize().Width;
            if (rtl) x -= width;
            child.Arrange({ x, 0, width, size.Height });
            if (!rtl) x += width;
        }
        return size;
    }
#else
#include "Controls.Tabular.TableViewCellsPanel.factory.g.inl"
#endif
