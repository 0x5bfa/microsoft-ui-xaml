// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.VariableSizedWrapGrid.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct VariableSizedWrapGrid : generated::VariableSizedWrapGridT<VariableSizedWrapGrid>
    {
        static double DefaultItemWidth();
        static double DefaultItemHeight();
        static int32_t DefaultMaximumRowsOrColumns();
        static Controls::Orientation DefaultOrientation();
        static int32_t DefaultColumnSpan();
        static int32_t DefaultRowSpan();

        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;

    private:
        struct Tile
        {
            int64_t column{}, row{}, width{}, height{};
        };
        std::vector<Tile> tiles;
        Size cell{};
        int64_t columns{}, rows{};
    };
}
