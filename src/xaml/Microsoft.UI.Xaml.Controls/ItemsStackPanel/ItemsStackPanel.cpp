// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ItemsStackPanel.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::Orientation ItemsStackPanel::DefaultOrientation() { return Controls::Orientation::Vertical; }

    double ItemsStackPanel::DefaultCacheLength() { return 4; }

    bool ItemsStackPanel::DefaultAreStickyGroupHeadersEnabled() { return true; }

    Controls::ItemsUpdatingScrollMode ItemsStackPanel::ItemsUpdatingScrollMode() { return mode; }

    void ItemsStackPanel::ItemsUpdatingScrollMode(Controls::ItemsUpdatingScrollMode value) { mode = value; }

    int32_t ItemsStackPanel::FirstCacheIndex() { return layout.firstCache; }

    int32_t ItemsStackPanel::LastCacheIndex() { return layout.lastCache; }

    int32_t ItemsStackPanel::FirstVisibleIndex() { return layout.firstVisible; }

    int32_t ItemsStackPanel::LastVisibleIndex() { return layout.lastVisible; }

    Controls::PanelScrollingDirection ItemsStackPanel::ScrollingDirection() { return layout.direction; }

    void ItemsStackPanel::replacing(Property const& key, Object const& old, Object const& value)
    {
            if (&key == &CacheLengthDescriptor && value && unbox_value<double>(value) < 0)
                throw hresult_invalid_argument();
            Panel::replacing(key, old, value);
        }

    ItemsStackPanel::Size ItemsStackPanel::MeasureOverride(Size const& available)
    {
            ItemLayout::Options options;
            options.vertical = Orientation() == Controls::Orientation::Vertical;
            options.updating = mode;
            options.cache = float(CacheLength());
            options.sticky = AreStickyGroupHeadersEnabled();
            options.padding = GroupPadding();
            options.placement = GroupHeaderPlacement();
            return layout.measure(*this, available, options);
        }

    ItemsStackPanel::Size ItemsStackPanel::ArrangeOverride(Size const& size) { return layout.arrange(size); }

    ItemsStackPanel::Visuals ItemsStackPanel::children() { return layout.paint_order(Panel::children()); }
}
