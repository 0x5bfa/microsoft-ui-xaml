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
        Controls::BackgroundSizing sizing() override { return BackgroundSizing(); }
        Media::Brush BorderBrushProtected() override { return BorderBrush(); }
        void BorderBrushProtected(Media::Brush const& value) override { BorderBrush(value); }
        Xaml::Thickness BorderThicknessProtected() override { return BorderThickness(); }
        void BorderThicknessProtected(Xaml::Thickness const& value) override { BorderThickness(value); }
        Xaml::CornerRadius CornerRadiusProtected() override { return CornerRadius(); }
        void CornerRadiusProtected(Xaml::CornerRadius const& value) override { CornerRadius(value); }
        mux::runtime::tracker_ref<Controls::RowDefinitionCollection> rows{ tracking };
        mux::runtime::tracker_ref<Controls::ColumnDefinitionCollection> columns{ tracking };
    };
}
