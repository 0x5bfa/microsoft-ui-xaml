// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/LoopingSelectorPanel/LoopingSelectorPanel.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/PivotHeaderPanel/PivotHeaderPanel.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/PivotPanel/PivotPanel.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    PivotHeaderPanel::Size PivotHeaderPanel::MeasureOverride(Size const& available)
    {
        Size result{};
        for (auto const& child : children())
        {
            child.Measure({ INFINITY, available.Height });
            auto size = child.DesiredSize();
            result.Width += size.Width;
            result.Height = std::max(result.Height, size.Height);
        }
        return result;
    }

    PivotHeaderPanel::Size PivotHeaderPanel::ArrangeOverride(Size const& available)
    {
        float x{};
        for (auto const& child : children())
        {
            auto width = child.DesiredSize().Width;
            child.Arrange({ x, 0, width, available.Height });
            x += width;
        }
        return available;
    }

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
}
