// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsStackPanel.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/VirtualizingPanel/ItemLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsStackPanel : generated::ItemsStackPanelT<ItemsStackPanel>
    {
        static Controls::Orientation DefaultOrientation() { return Controls::Orientation::Vertical; }
        static double DefaultCacheLength() { return 4; }
        static bool DefaultAreStickyGroupHeadersEnabled() { return true; }
        Controls::ItemsUpdatingScrollMode ItemsUpdatingScrollMode() { return mode; }
        void ItemsUpdatingScrollMode(Controls::ItemsUpdatingScrollMode value) { mode = value; }
        int32_t FirstCacheIndex() { return layout.firstCache; }
        int32_t LastCacheIndex() { return layout.lastCache; }
        int32_t FirstVisibleIndex() { return layout.firstVisible; }
        int32_t LastVisibleIndex() { return layout.lastVisible; }
        Controls::PanelScrollingDirection ScrollingDirection() { return layout.direction; }
        void replacing(Property const& key, Object const& old, Object const& value) override
        {
            if (&key == &CacheLengthDescriptor && value && unbox_value<double>(value) < 0)
                throw hresult_invalid_argument();
            Panel::replacing(key, old, value);
        }
        Size MeasureOverride(Size const& available) override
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
        Size ArrangeOverride(Size const& size) override { return layout.arrange(size); }
        Visuals children() override { return layout.paint_order(Panel::children()); }

    private:
        Controls::ItemsUpdatingScrollMode mode{ Controls::ItemsUpdatingScrollMode::KeepItemsInView };
        ItemLayout layout{ tracking };
    };
}
