// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ItemsWrapGrid.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::Orientation ItemsWrapGrid::DefaultOrientation() { return Controls::Orientation::Vertical; }

    double ItemsWrapGrid::DefaultCacheLength() { return 4; }

    bool ItemsWrapGrid::DefaultAreStickyGroupHeadersEnabled() { return true; }

    double ItemsWrapGrid::DefaultItemWidth() { return NAN; }

    double ItemsWrapGrid::DefaultItemHeight() { return NAN; }

    int32_t ItemsWrapGrid::DefaultMaximumRowsOrColumns() { return -1; }

    int32_t ItemsWrapGrid::FirstCacheIndex() { return layout.firstCache; }

    int32_t ItemsWrapGrid::LastCacheIndex() { return layout.lastCache; }

    int32_t ItemsWrapGrid::FirstVisibleIndex() { return layout.firstVisible; }

    int32_t ItemsWrapGrid::LastVisibleIndex() { return layout.lastVisible; }

    Controls::PanelScrollingDirection ItemsWrapGrid::ScrollingDirection() { return layout.direction; }

    void ItemsWrapGrid::replacing(Property const& key, Object const& old, Object const& value)
    {
            if (&key == &CacheLengthDescriptor && value && unbox_value<double>(value) < 0)
                throw hresult_invalid_argument();
            Panel::replacing(key, old, value);
        }

    ItemsWrapGrid::Size ItemsWrapGrid::MeasureOverride(Size const& available)
    {
            ItemLayout::Options options;
            options.vertical = Orientation() == Controls::Orientation::Horizontal;
            options.wrap = true;
            options.cell = { float(ItemWidth()), float(ItemHeight()) };
            options.maximum = MaximumRowsOrColumns();
            options.cache = float(CacheLength());
            options.sticky = AreStickyGroupHeadersEnabled();
            options.padding = GroupPadding();
            options.placement = GroupHeaderPlacement();
            return layout.measure(*this, available, options);
        }

    ItemsWrapGrid::Size ItemsWrapGrid::ArrangeOverride(Size const& size) { return layout.arrange(size); }

    ItemsWrapGrid::Visuals ItemsWrapGrid::children() { return layout.paint_order(Panel::children()); }
}
