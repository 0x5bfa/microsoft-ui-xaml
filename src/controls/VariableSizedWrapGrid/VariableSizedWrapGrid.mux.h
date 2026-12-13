// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.VariableSizedWrapGrid.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct VariableSizedWrapGrid : generated::VariableSizedWrapGridT<VariableSizedWrapGrid>
    {
        static double DefaultItemWidth() { return NAN; }
        static double DefaultItemHeight() { return NAN; }
        static int32_t DefaultMaximumRowsOrColumns() { return -1; }
        static Controls::Orientation DefaultOrientation() { return Controls::Orientation::Vertical; }
        static int32_t DefaultColumnSpan() { return 1; }
        static int32_t DefaultRowSpan() { return 1; }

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
