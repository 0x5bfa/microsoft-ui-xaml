// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PICKERPANELS)
    PivotPanel::Size PivotPanel::MeasureOverride(Size const& available)
    {
        Size result{};
        for (auto const& child : children())
        {
            child.Measure(available);
            if (child.Visibility() == Xaml::Visibility::Collapsed) continue;
            auto size = child.DesiredSize();
            result.Width = std::max(result.Width, size.Width);
            result.Height = std::max(result.Height, size.Height);
        }
        return result;
    }

    PivotPanel::Size PivotPanel::ArrangeOverride(Size const& available)
    {
        for (auto const& child : children()) child.Arrange({ 0, 0, available.Width, available.Height });
        if (std::exchange(interval, available.Width) != available.Width)
            raise<winrt::Windows::Foundation::EventHandler<Object>>(
                L"Microsoft.UI.Xaml.Controls.Primitives.PivotPanel.HorizontalSnapPointsChanged", self(), Object{ nullptr });
        return available;
    }
#else
#include "Controls.Primitives.PivotPanel.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    bool PivotPanel::AreHorizontalSnapPointsRegular() { return true; }

    bool PivotPanel::AreVerticalSnapPointsRegular() { return true; }

    winrt::Windows::Foundation::Collections::IVectorView<float> PivotPanel::GetIrregularSnapPoints(
            Controls::Orientation, Primitives::SnapPointsAlignment) { throw hresult_error(E_FAIL); }

    float PivotPanel::GetRegularSnapPoints(Controls::Orientation, Primitives::SnapPointsAlignment, float& offset)
    {
            offset = interval * 0.5f;
            return interval;
        }
}
#endif
