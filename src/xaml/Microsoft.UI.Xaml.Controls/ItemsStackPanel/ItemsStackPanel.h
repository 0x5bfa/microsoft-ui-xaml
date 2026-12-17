// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsStackPanel.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls/VirtualizingPanel/ItemLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsStackPanel : generated::ItemsStackPanelT<ItemsStackPanel>
    {
        static Controls::Orientation DefaultOrientation();
        static double DefaultCacheLength();
        static bool DefaultAreStickyGroupHeadersEnabled();
        Controls::ItemsUpdatingScrollMode ItemsUpdatingScrollMode();
        void ItemsUpdatingScrollMode(Controls::ItemsUpdatingScrollMode value);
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
        Controls::ItemsUpdatingScrollMode mode{ Controls::ItemsUpdatingScrollMode::KeepItemsInView };
        ItemLayout layout{ tracking };
    };
}
