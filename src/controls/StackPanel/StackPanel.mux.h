// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.StackPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct StackPanel : generated::StackPanelT<StackPanel>
    {
        static Controls::Orientation DefaultOrientation() { return Controls::Orientation::Vertical; }
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        Xaml::Thickness inset() override;
        using Alignment = Primitives::SnapPointsAlignment;
        bool AreHorizontalSnapPointsRegular();
        bool AreVerticalSnapPointsRegular();
        winrt::Windows::Foundation::Collections::IVectorView<float> GetIrregularSnapPoints(Controls::Orientation, Alignment);
        float GetRegularSnapPoints(Controls::Orientation, Alignment, float& offset);
        void GetInsertionIndexes(winrt::Windows::Foundation::Point const&, int32_t& first, int32_t& second);
        void changed(Property const&) override;
        Controls::BackgroundSizing sizing() override { return BackgroundSizing(); }
        Media::Brush BorderBrushProtected() override { return BorderBrush(); }
        void BorderBrushProtected(Media::Brush const& value) override { BorderBrush(value); }
        Xaml::Thickness BorderThicknessProtected() override { return BorderThickness(); }
        void BorderThicknessProtected(Xaml::Thickness const& value) override { BorderThickness(value); }
        Xaml::CornerRadius CornerRadiusProtected() override { return CornerRadius(); }
        void CornerRadiusProtected(Xaml::CornerRadius const& value) override { CornerRadius(value); }
    private:
        struct SnapPoints
        {
            Controls::Orientation axis;
            bool regular;
            float leading, trailing;
            std::vector<float> lengths;
            bool operator==(SnapPoints const&) const = default;
        };
        std::optional<SnapPoints> queried;
        SnapPoints snap_points();
        void notify_snap_points();
    };
}
