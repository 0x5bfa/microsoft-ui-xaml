// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.StackPanel.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct StackPanel : generated::StackPanelT<StackPanel>
    {
        static Controls::Orientation DefaultOrientation();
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
        Controls::BackgroundSizing sizing() override;
        Media::Brush BorderBrushProtected() override;
        void BorderBrushProtected(Media::Brush const& value) override;
        Xaml::Thickness BorderThicknessProtected() override;
        void BorderThicknessProtected(Xaml::Thickness const& value) override;
        Xaml::CornerRadius CornerRadiusProtected() override;
        void CornerRadiusProtected(Xaml::CornerRadius const& value) override;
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
