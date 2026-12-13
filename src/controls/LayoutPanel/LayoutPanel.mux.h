// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.LayoutPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct LayoutPanel : generated::LayoutPanelT<LayoutPanel>
    {
        ~LayoutPanel();
        void replaced(Property const&, Object const&, Object const&) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        Xaml::Thickness inset() override;
        Media::Brush BorderBrushProtected() override { return BorderBrush(); }
        void BorderBrushProtected(Media::Brush const& value) override { BorderBrush(value); }
        Xaml::Thickness BorderThicknessProtected() override { return BorderThickness(); }
        void BorderThicknessProtected(Xaml::Thickness const& value) override { BorderThickness(value); }
        Xaml::CornerRadius CornerRadiusProtected() override { return CornerRadius(); }
        void CornerRadiusProtected(Xaml::CornerRadius const& value) override { CornerRadius(value); }
    private:
        mux::runtime::tracker_ref<Controls::LayoutContext> context{ tracking };
        event_token measureToken{}, arrangeToken{};
        void release(Controls::Layout const&);
    };
}
