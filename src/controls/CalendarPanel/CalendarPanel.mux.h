// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.CalendarPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct CalendarPanel : generated::CalendarPanelT<CalendarPanel>
    {
        void dimensions(int columns, int rows, int offset = 0, float minHeight = 40, int startRow = 0, int totalRows = 0)
        {
            if (columns < 1 || rows < 1 || offset < 0 || offset >= columns) throw hresult_invalid_argument();
            width = columns;
            height = rows;
            first = offset;
            realizedRow = startRow;
            extent = totalRows;
            minimum = minHeight;
            InvalidateMeasure();
        }

        Size MeasureOverride(Size const& available) override
        {
            auto items = children();
            auto rows = row_count(items.size());
            Size cell{ 40, minimum };
            Size limit{ available.Width / width, extent ? minimum : available.Height / rows };
            for (auto const& child : items)
            {
                child.Measure(limit);
                auto desired = child.DesiredSize();
                cell.Width = std::max(cell.Width, desired.Width);
                if (!extent) cell.Height = std::max(cell.Height, desired.Height);
            }
            return { std::min(available.Width, cell.Width * width), std::min(available.Height, cell.Height * rows) };
        }

        Size ArrangeOverride(Size const& finalSize) override
        {
            auto items = children();
            float cellWidth = finalSize.Width / width;
            float cellHeight = finalSize.Height / row_count(items.size());
            int slot = first;
            for (auto const& child : items)
            {
                int column = slot % width;
                int row = realizedRow + slot / width;
                child.Arrange({ column * cellWidth, row * cellHeight, cellWidth, cellHeight });
                ++slot;
            }
            return finalSize;
        }

        int width{ 7 }, height{ 1 }, first{};

    private:
        int realizedRow{}, extent{};
        float minimum{ 40 };
        int row_count(size_t count) const
        {
            if (extent) return std::max(height, extent);
            return std::max(height, static_cast<int>((first + count + width - 1) / width));
        }
    };
}
