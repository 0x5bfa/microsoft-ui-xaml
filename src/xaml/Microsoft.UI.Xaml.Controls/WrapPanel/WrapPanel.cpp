// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/WrapPanel/WrapPanel.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    WrapPanel::Size WrapPanel::MeasureOverride(Size const& available)
    {
        auto p = Padding();
        Size limit{ std::max(0.f, available.Width - float(p.Left + p.Right)),
            std::max(0.f, available.Height - float(p.Top + p.Bottom)) };
        auto items = children();
        for (auto const& child : items) child.Measure(limit);
        return update_rows(items, available);
    }

    WrapPanel::Size WrapPanel::ArrangeOverride(Size const& size)
    {
        auto items = children();
        auto length = Orientation() == Controls::Orientation::Horizontal ? size.Width : size.Height;
        if (items.size() != slots.size() || length < measuredLength ||
            ItemsStretch() == Controls::WrapPanelItemsStretch::Last)
            update_rows(items, size);
        for (size_t i = 0; i < items.size(); ++i) items[i].Arrange(slots[i]);
        return size;
    }

    WrapPanel::Size WrapPanel::update_rows(Visuals const& items, Size available)
    {
        // Work along the line (u) and across lines (v). Each slot gets the
        // height of its tallest sibling once the line is complete.
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        auto p = Padding();
        float start = float(vertical ? p.Top : p.Left), end = float(vertical ? p.Bottom : p.Right);
        float u = start, v = float(vertical ? p.Left : p.Top);
        float limit = vertical ? available.Height : available.Width;
        float gap = float(ItemSpacing()), lineGap = float(LineSpacing());
        float height{}, width = start;
        size_t first{};
        bool empty = true;
        slots.assign(items.size(), Rect{});
        auto finish = [&](size_t last)
        {
            for (size_t j = first; j < last; ++j)
            {
                if (items[j].Visibility() == Xaml::Visibility::Collapsed) continue;
                if (vertical) slots[j].Width = height;
                else slots[j].Height = height;
            }
        };
        for (size_t i = 0; i < items.size(); ++i)
        {
            auto const& item = items[i];
            if (item.Visibility() == Xaml::Visibility::Collapsed) continue;
            auto desired = item.DesiredSize();
            float length = vertical ? desired.Height : desired.Width;
            if (!empty && u + length + end > limit)
            {
                finish(i);
                first = i;
                u = start;
                v += height + lineGap;
                height = 0;
            }
            if (i + 1 == items.size() && ItemsStretch() == Controls::WrapPanelItemsStretch::Last && std::isfinite(limit))
                length = std::max(0.f, limit - u);
            slots[i] = vertical ? Rect{ v, u, 0, length } : Rect{ u, v, length, 0 };
            height = std::max(height, vertical ? desired.Width : desired.Height);
            u += length + gap;
            width = std::max(width, u);
            empty = false;
        }
        finish(items.size());
        measuredLength = width + end;
        auto across = v + height + float(vertical ? p.Right : p.Bottom);
        return vertical ? Size{ across, measuredLength } : Size{ measuredLength, across };
    }

    Controls::Orientation WrapPanel::DefaultOrientation() { return Controls::Orientation::Horizontal; }
}
