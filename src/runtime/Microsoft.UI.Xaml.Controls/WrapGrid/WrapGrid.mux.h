// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.WrapGrid.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/WrapGrid/WrapLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct WrapGrid : generated::WrapGridT<WrapGrid>
    {
        static Axis DefaultOrientation() { return Axis::Vertical; }
        static double DefaultItemWidth() { return NAN; }
        static double DefaultItemHeight() { return NAN; }
        static int32_t DefaultMaximumRowsOrColumns() { return -1; }

        Axis axis() override { return Orientation() == Axis::Horizontal ? Axis::Vertical : Axis::Horizontal; }
        ItemLayout::Options options() override
        {
            auto result = VirtualizingPanel::options();
            result.wrap = true;
            result.buffer = 0;
            result.cell = { float(ItemWidth()), float(ItemHeight()) };
            result.maximum = MaximumRowsOrColumns();
            result.horizontal = HorizontalChildrenAlignment();
            result.verticalAlignment = VerticalChildrenAlignment();
            return result;
        }

        Size MeasureOverride(Size const& available) override
        {
            auto required = VirtualizingPanel::MeasureOverride(available);
            if (!layout.count) return required;
            auto lines = (layout.count - 1) / layout.perLine + 1;
            auto columns = layout.vertical ? layout.perLine : lines;
            auto rows = layout.vertical ? lines : layout.perLine;
            wrap::Alignment x(HorizontalChildrenAlignment(), available.Width, required.Width, columns);
            wrap::Alignment y(VerticalChildrenAlignment(), available.Height, required.Height, rows);
            return { required.Width + x.extra(columns), required.Height + y.extra(rows) };
        }
    };
}
