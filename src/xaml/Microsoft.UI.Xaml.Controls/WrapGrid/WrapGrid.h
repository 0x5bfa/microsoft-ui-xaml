// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.WrapGrid.mux.g.h"
#include "xaml/Microsoft.UI.Xaml.Controls/WrapGrid/WrapLayout.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct WrapGrid : generated::WrapGridT<WrapGrid>
    {
        static Axis DefaultOrientation();
        static double DefaultItemWidth();
        static double DefaultItemHeight();
        static int32_t DefaultMaximumRowsOrColumns();

        Axis axis() override;
        ItemLayout::Options options() override;

        Size MeasureOverride(Size const& available) override;
    };
}
