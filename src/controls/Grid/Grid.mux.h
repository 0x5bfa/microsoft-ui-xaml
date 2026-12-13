// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Grid.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Grid : generated::GridT<Grid>
    {
        Controls::RowDefinitionCollection RowDefinitions();
        Controls::ColumnDefinitionCollection ColumnDefinitions();
        static int32_t DefaultRowSpan() { return 1; }
        static int32_t DefaultColumnSpan() { return 1; }
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        Size layout(Size, bool arrange);
        Xaml::Thickness inset() override;
        void paint(Surface&, Rect const&, double) override;
        mux::runtime::tracker_ref<Controls::RowDefinitionCollection> rows{ tracking };
        mux::runtime::tracker_ref<Controls::ColumnDefinitionCollection> columns{ tracking };
    };
}
