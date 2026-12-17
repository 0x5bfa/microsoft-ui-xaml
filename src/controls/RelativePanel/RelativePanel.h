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
        Controls::BackgroundSizing sizing() override;
        Media::Brush BorderBrushProtected() override;
        void BorderBrushProtected(Media::Brush const& value) override;
        Xaml::Thickness BorderThicknessProtected() override;
        void BorderThicknessProtected(Xaml::Thickness const& value) override;
        Xaml::CornerRadius CornerRadiusProtected() override;
        void CornerRadiusProtected(Xaml::CornerRadius const& value) override;

    private:
        friend struct RelativePanelLayoutTestAccess;
        struct LayoutSlot { Rect measure, arrange; };
        Size layout(Size, bool, std::span<LayoutSlot> = {});
    };
}
