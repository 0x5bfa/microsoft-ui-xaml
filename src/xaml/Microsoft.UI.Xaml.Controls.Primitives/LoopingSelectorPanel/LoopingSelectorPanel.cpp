// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_PICKERPANELS)
    LoopingSelectorPanel::Size LoopingSelectorPanel::MeasureOverride(Size const& available)
    {
        Size result{};
        auto values = children();
        for (auto const& child : values)
        {
            child.Measure({ available.Width, INFINITY });
            auto size = child.DesiredSize();
            result.Width = std::max(result.Width, size.Width);
            result.Height = std::max(result.Height, size.Height);
        }
        result.Height *= float(values.size());
        return result;
    }

    LoopingSelectorPanel::Size LoopingSelectorPanel::ArrangeOverride(Size const& available)
    {
        auto values = children();
        auto height = values.empty() ? 0.f : available.Height / float(values.size());
        float y{};
        for (auto const& child : values)
        {
            child.Arrange({ 0, y, available.Width, height });
            y += height;
        }
        if (std::exchange(interval, height) != height)
            raise<winrt::Windows::Foundation::EventHandler<Object>>(
                L"Microsoft.UI.Xaml.Controls.Primitives.LoopingSelectorPanel.VerticalSnapPointsChanged", self(), Object{ nullptr });
        return available;
    }
#else
#include "Controls.Primitives.LoopingSelectorPanel.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    bool LoopingSelectorPanel::AreHorizontalSnapPointsRegular() { return true; }

    bool LoopingSelectorPanel::AreVerticalSnapPointsRegular() { return true; }

    winrt::Windows::Foundation::Collections::IVectorView<float> LoopingSelectorPanel::GetIrregularSnapPoints(
            Controls::Orientation, Primitives::SnapPointsAlignment) { throw hresult_error(E_FAIL); }

    float LoopingSelectorPanel::GetRegularSnapPoints(Controls::Orientation, Primitives::SnapPointsAlignment, float& offset)
    {
            offset = interval * 0.5f;
            return interval;
        }
}
#endif
