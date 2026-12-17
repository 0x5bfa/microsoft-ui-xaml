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
        static int32_t DefaultRowSpan();
        static int32_t DefaultColumnSpan();
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        Size layout(Size, bool arrange);
        Xaml::Thickness inset() override;
        Controls::BackgroundSizing sizing() override;
        Media::Brush BorderBrushProtected() override;
        void BorderBrushProtected(Media::Brush const& value) override;
        Xaml::Thickness BorderThicknessProtected() override;
        void BorderThicknessProtected(Xaml::Thickness const& value) override;
        Xaml::CornerRadius CornerRadiusProtected() override;
        void CornerRadiusProtected(Xaml::CornerRadius const& value) override;
        mux::runtime::tracker_ref<Controls::RowDefinitionCollection> rows{ tracking };
        mux::runtime::tracker_ref<Controls::ColumnDefinitionCollection> columns{ tracking };
    };
}
