// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.CalendarPanel.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    void CalendarPanel::dimensions(int columns, int rows, int offset , float minHeight , int startRow , int totalRows )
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

    CalendarPanel::Size CalendarPanel::MeasureOverride(Size const& available)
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

    CalendarPanel::Size CalendarPanel::ArrangeOverride(Size const& finalSize)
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

    int CalendarPanel::row_count(size_t count) const
    {
            if (extent) return std::max(height, extent);
            return std::max(height, static_cast<int>((first + count + width - 1) / width));
        }
}
