// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.RelativePanel.mux.g.h"
#include <span>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct RelativePanel : generated::RelativePanelT<RelativePanel>
    {
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        Xaml::Thickness inset() override;
        Controls::BackgroundSizing sizing() override { return BackgroundSizing(); }
        Media::Brush BorderBrushProtected() override { return BorderBrush(); }
        void BorderBrushProtected(Media::Brush const& value) override { BorderBrush(value); }
        Xaml::Thickness BorderThicknessProtected() override { return BorderThickness(); }
        void BorderThicknessProtected(Xaml::Thickness const& value) override { BorderThickness(value); }
        Xaml::CornerRadius CornerRadiusProtected() override { return CornerRadius(); }
        void CornerRadiusProtected(Xaml::CornerRadius const& value) override { CornerRadius(value); }

    private:
        friend struct RelativePanelLayoutTestAccess;
        struct LayoutSlot { Rect measure, arrange; };
        Size layout(Size, bool, std::span<LayoutSlot> = {});
    };
}
