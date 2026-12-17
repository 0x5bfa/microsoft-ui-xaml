// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.WrapGrid.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    WrapGrid::Axis WrapGrid::DefaultOrientation() { return Axis::Vertical; }

    double WrapGrid::DefaultItemWidth() { return NAN; }

    double WrapGrid::DefaultItemHeight() { return NAN; }

    int32_t WrapGrid::DefaultMaximumRowsOrColumns() { return -1; }

    WrapGrid::Axis WrapGrid::axis() { return Orientation() == Axis::Horizontal ? Axis::Vertical : Axis::Horizontal; }

    ItemLayout::Options WrapGrid::options()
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

    WrapGrid::Size WrapGrid::MeasureOverride(Size const& available)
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
}
