// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/VariableSizedWrapGrid/VariableSizedWrapGrid.h"
#include "xaml/Microsoft.UI.Xaml.Controls/WrapGrid/WrapLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    VariableSizedWrapGrid::Size VariableSizedWrapGrid::MeasureOverride(Size const& available)
    {
        auto items = children();
        tiles.clear();
        columns = rows = 0;
        if (items.empty()) return {};

        bool vertical = Orientation() == Controls::Orientation::Vertical;
        int64_t totalWidth{}, totalHeight{};
        for (auto const& item : items)
        {
            Tile tile{ 0, 0, std::max(1, GetColumnSpan(item)), std::max(1, GetRowSpan(item)) };
            totalWidth += tile.width;
            totalHeight += tile.height;
            tiles.push_back(tile);
        }

        auto width = float(ItemWidth()), height = float(ItemHeight());
        items.front().Measure({ std::isnan(width) ? available.Width : width * float(tiles.front().width),
            std::isnan(height) ? available.Height : height * float(tiles.front().height) });
        auto first = items.front().DesiredSize();
        cell = { std::isnan(width) ? first.Width : width, std::isnan(height) ? first.Height : height };
        for (size_t i = 1; i < items.size(); ++i)
            items[i].Measure({ cell.Width * float(tiles[i].width), cell.Height * float(tiles[i].height) });

        auto maxColumns = wrap::capacity(available.Width, cell.Width, totalWidth, vertical ? -1 : MaximumRowsOrColumns());
        auto maxRows = wrap::capacity(available.Height, cell.Height, totalHeight, vertical ? MaximumRowsOrColumns() : -1);
        auto capacity = vertical ? maxRows : maxColumns;
        auto lines = vertical ? maxColumns : maxRows;

        // The occupancy cursor advances monotonically. Store the first free
        // line for each run of cells instead of allocating every spanned cell.
        std::map<int64_t, int64_t> occupied{ { 0, 0 }, { capacity, 0 } };
        int64_t u{}, v{};
        for (size_t i = 0; i < tiles.size(); ++i)
        {
            auto& tile = tiles[i];
            auto span = std::min(capacity, vertical ? tile.height : tile.width);
            auto depth = vertical ? tile.width : tile.height;
            while (v < lines)
            {
                bool fullScan = u == 0;
                auto nextLine = lines;
                while (u + span <= capacity)
                {
                    auto it = std::prev(occupied.upper_bound(u));
                    while (it->first < u + span && it->second <= v) ++it;
                    if (it->first >= u + span) break;
                    nextLine = std::min(nextLine, it->second);
                    u = std::next(it)->first;
                }
                if (u + span <= capacity) break;
                // A partial scan must restart at the beginning of the next
                // line. A full scan may skip lines with identical occupancy.
                if (fullScan) v = nextLine;
                else ++v;
                u = 0;
            }
            if (v >= lines) { tiles.resize(i); break; }

            depth = std::min(depth, lines - v);
            auto end = u + span;
            auto tail = std::prev(occupied.upper_bound(end))->second;
            occupied.erase(occupied.lower_bound(u), occupied.lower_bound(end));
            occupied[u] = v + depth;
            occupied[end] = tail;
            tile = vertical ? Tile{ v, u, depth, span } : Tile{ u, v, span, depth };
            columns = std::max(columns, tile.column + tile.width);
            rows = std::max(rows, tile.row + tile.height);
            u = end;
        }

        float w = cell.Width * float(columns), h = cell.Height * float(rows);
        wrap::Alignment x(HorizontalChildrenAlignment(), available.Width, w, columns);
        wrap::Alignment y(VerticalChildrenAlignment(), available.Height, h, rows);
        return { w + x.extra(columns), h + y.extra(rows) };
    }

    VariableSizedWrapGrid::Size VariableSizedWrapGrid::ArrangeOverride(Size const& size)
    {
        auto items = children();
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        wrap::Alignment x(HorizontalChildrenAlignment(), size.Width, cell.Width * float(columns), columns);
        wrap::Alignment y(VerticalChildrenAlignment(), size.Height, cell.Height * float(rows), rows);
        for (size_t i = 0; i < items.size(); ++i)
        {
            if (i >= tiles.size()) { items[i].Arrange({}); continue; }
            auto const& tile = tiles[i];
            auto w = cell.Width * float(tile.width), h = cell.Height * float(tile.height);
            // A tile can extend past MaximumRowsOrColumns if space remains.
            if (vertical && tile.row == 0)
                h = std::max(h, std::min(size.Height, float(GetRowSpan(items[i])) * cell.Height));
            if (!vertical && tile.column == 0)
                w = std::max(w, std::min(size.Width, float(GetColumnSpan(items[i])) * cell.Width));
            auto index = int64_t(i);
            auto dx = x.offset(vertical ? index / rows : index % columns);
            auto dy = y.offset(vertical ? index % rows : index / columns);
            items[i].Arrange({ cell.Width * float(tile.column) + dx, cell.Height * float(tile.row) + dy, w, h });
        }
        return size;
    }

    double VariableSizedWrapGrid::DefaultItemWidth() { return NAN; }

    double VariableSizedWrapGrid::DefaultItemHeight() { return NAN; }

    int32_t VariableSizedWrapGrid::DefaultMaximumRowsOrColumns() { return -1; }

    Controls::Orientation VariableSizedWrapGrid::DefaultOrientation() { return Controls::Orientation::Vertical; }

    int32_t VariableSizedWrapGrid::DefaultColumnSpan() { return 1; }

    int32_t VariableSizedWrapGrid::DefaultRowSpan() { return 1; }
}
