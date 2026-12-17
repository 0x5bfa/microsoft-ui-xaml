// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Panel/Panel.h"
#include "xaml/Microsoft.UI.Xaml.Controls/StackPanel/StackPanel.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Xaml::Thickness StackPanel::inset()
    {
        auto p = Padding(), b = BorderThickness();
        return { p.Left + b.Left, p.Top + b.Top, p.Right + b.Right, p.Bottom + b.Bottom };
    }

    StackPanel::Size StackPanel::MeasureOverride(Size const& available)
    {
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        auto pad = inset();
        float w = float(pad.Left + pad.Right), h = float(pad.Top + pad.Bottom);
        Size limit{ vertical ? std::max(0.f, available.Width - w) : INFINITY,
            vertical ? INFINITY : std::max(0.f, available.Height - h) };
        float length{}, breadth{}, gap{};
        for (auto const& child : children())
        {
            child.Measure(limit);
            if (child.Visibility() == Xaml::Visibility::Collapsed) continue;
            auto desired = child.DesiredSize();
            length += gap + (vertical ? desired.Height : desired.Width);
            breadth = std::max(breadth, vertical ? desired.Width : desired.Height);
            gap = float(Spacing());
        }
        return { w + (vertical ? breadth : length), h + (vertical ? length : breadth) };
    }

    StackPanel::Size StackPanel::ArrangeOverride(Size const& size)
    {
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        auto p = inset();
        float x = float(p.Left), y = float(p.Top), gap{};
        auto w = std::max(0.f, size.Width - float(p.Left + p.Right));
        auto h = std::max(0.f, size.Height - float(p.Top + p.Bottom));
        for (auto const& child : children())
        {
            if (child.Visibility() == Xaml::Visibility::Collapsed) { child.Arrange({}); continue; }
            auto desired = child.DesiredSize();
            if (vertical)
            {
                child.Arrange({ x, y + gap, w, desired.Height });
                y += gap + desired.Height;
            }
            else
            {
                child.Arrange({ x + gap, y, desired.Width, h });
                x += gap + desired.Width;
            }
            gap = float(Spacing());
        }
        notify_snap_points();
        return size;
    }

    bool StackPanel::AreHorizontalSnapPointsRegular()
    {
        return Orientation() == Controls::Orientation::Horizontal && AreScrollSnapPointsRegular();
    }

    bool StackPanel::AreVerticalSnapPointsRegular()
    {
        return Orientation() == Controls::Orientation::Vertical && AreScrollSnapPointsRegular();
    }

    StackPanel::SnapPoints StackPanel::snap_points()
    {
        auto axis = Orientation();
        bool vertical = axis == Controls::Orientation::Vertical;
        auto margin = Margin();
        SnapPoints points{ axis, AreScrollSnapPointsRegular(), float(vertical ? margin.Top : margin.Left),
            float(vertical ? margin.Bottom : margin.Right), {} };
        for (auto const& child : children())
        {
            auto size = child.DesiredSize();
            points.lengths.push_back(vertical ? size.Height : size.Width);
            if (points.regular) break;
        }
        return points;
    }

    winrt::Windows::Foundation::Collections::IVectorView<float> StackPanel::GetIrregularSnapPoints(
        Controls::Orientation axis, Alignment alignment)
    {
        std::vector<float> values;
        if (axis == Orientation())
        {
            if (AreScrollSnapPointsRegular()) throw hresult_error(E_FAIL);
            queried = snap_points();
            float position{};
            for (auto length : queried->lengths)
            {
                float point = position + queried->leading;
                if (alignment == Alignment::Far) point += length;
                else if (alignment == Alignment::Center) point += length / 2;
                else if (values.empty()) point = 0;
                values.push_back(point);
                position += length;
            }
        }
        return single_threaded_vector<float>(std::move(values)).GetView();
    }

    float StackPanel::GetRegularSnapPoints(Controls::Orientation axis, Alignment alignment, float& offset)
    {
        offset = 0;
        if (axis != Orientation()) return 0;
        if (!AreScrollSnapPointsRegular()) throw hresult_error(E_FAIL);
        queried = snap_points();
        if (queried->lengths.empty()) return 0;
        auto interval = queried->lengths.front();
        offset = alignment == Alignment::Far ? queried->trailing : queried->leading;
        if (alignment == Alignment::Center) offset += interval / 2;
        return interval;
    }

    void StackPanel::notify_snap_points()
    {
        if (!queried || *queried == snap_points()) return;
        auto name = queried->axis == Controls::Orientation::Vertical
            ? L"Microsoft.UI.Xaml.Controls.StackPanel.VerticalSnapPointsChanged"
            : L"Microsoft.UI.Xaml.Controls.StackPanel.HorizontalSnapPointsChanged";
        // A handler can query the new points synchronously and arm the next notification.
        queried.reset();
        if (has_handler(name))
            raise<winrt::Windows::Foundation::EventHandler<Object>>(name, self(), make<winrt::Microsoft::UI::Xaml::implementation::RoutedEventArgs>());
    }

    void StackPanel::changed(Property const& property)
    {
        Panel::changed(property);
        if (&property == &AreScrollSnapPointsRegularDescriptor) notify_snap_points();
    }

    void StackPanel::GetInsertionIndexes(winrt::Windows::Foundation::Point const& position, int32_t& first, int32_t& second)
    {
        bool vertical = Orientation() == Controls::Orientation::Vertical;
        float point = vertical ? position.Y : position.X;
        int32_t index{};
        auto items = children();
        float end{};
        for (auto const& child : items)
        {
            auto size = child.DesiredSize();
            auto length = vertical ? size.Height : size.Width;
            end += length;
            if (point <= end - length / 2) break;
            ++index;
        }
        first = index - 1;
        second = index < static_cast<int32_t>(items.size()) ? index : -1;
    }

    Controls::Orientation StackPanel::DefaultOrientation() { return Controls::Orientation::Vertical; }

    Controls::BackgroundSizing StackPanel::sizing() { return BackgroundSizing(); }

    Media::Brush StackPanel::BorderBrushProtected() { return BorderBrush(); }

    void StackPanel::BorderBrushProtected(Media::Brush const& value) { BorderBrush(value); }

    Xaml::Thickness StackPanel::BorderThicknessProtected() { return BorderThickness(); }

    void StackPanel::BorderThicknessProtected(Xaml::Thickness const& value) { BorderThickness(value); }

    Xaml::CornerRadius StackPanel::CornerRadiusProtected() { return CornerRadius(); }

    void StackPanel::CornerRadiusProtected(Xaml::CornerRadius const& value) { CornerRadius(value); }
}
