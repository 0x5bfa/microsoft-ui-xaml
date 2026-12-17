// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsWrapGrid.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls/VirtualizingPanel/ItemLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsWrapGrid : generated::ItemsWrapGridT<ItemsWrapGrid>
    {
        static Controls::Orientation DefaultOrientation();
        static double DefaultCacheLength();
        static bool DefaultAreStickyGroupHeadersEnabled();
        static double DefaultItemWidth();
        static double DefaultItemHeight();
        static int32_t DefaultMaximumRowsOrColumns();
        int32_t FirstCacheIndex();
        int32_t LastCacheIndex();
        int32_t FirstVisibleIndex();
        int32_t LastVisibleIndex();
        Controls::PanelScrollingDirection ScrollingDirection();
        void replacing(Property const& key, Object const& old, Object const& value) override;
        Size MeasureOverride(Size const& available) override;
        Size ArrangeOverride(Size const& size) override;
        Visuals children() override;

    private:
        ItemLayout layout{ tracking };
    };
}
