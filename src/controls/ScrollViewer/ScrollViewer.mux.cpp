// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ContentControl/ContentControl.mux.h"
#include "controls/ContentPresenter/ContentPresenter.mux.h"
#include "controls/Control/Control.mux.h"
#include "controls/RangeBase/RangeBase.mux.h"
#include "controls/RangeBaseValueChangedEventArgs/RangeBaseValueChangedEventArgs.mux.h"
#include "controls/ScrollContentPresenter/ScrollContentPresenter.mux.h"
#include "controls/ScrollViewer/ScrollViewer.mux.h"
#include "controls/ScrollViewerViewChangedEventArgs/ScrollViewerViewChangedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    void ScrollViewer::OnApplyTemplate()
    {
        if (auto old = presenter.get()) old.ScrollOwner(nullptr);
        auto part = GetTemplateChild(L"ScrollContentPresenter").try_as<Controls::ScrollContentPresenter>();
        presenter = part;
        if (part)
        {
            part.ScrollOwner(self());
            template_binding(part, Controls::ContentPresenter::ContentProperty(), ContentProperty());
        }
    }

    ScrollViewer::Size ScrollViewer::MeasureOverride(Size const& size)
    {
        auto horizontal = HorizontalScrollMode() != ScrollMode::Disabled &&
            HorizontalScrollBarVisibility() != ScrollBarVisibility::Disabled;
        auto vertical = VerticalScrollMode() != ScrollMode::Disabled &&
            VerticalScrollBarVisibility() != ScrollBarVisibility::Disabled;
        if (auto part = presenter.get())
        {
            if (part.CanHorizontallyScroll() != horizontal) part.CanHorizontallyScroll(horizontal);
            if (part.CanVerticallyScroll() != vertical) part.CanVerticallyScroll(vertical);
        }
        if (Template()) return ContentControl::MeasureOverride(size);
        return measure_content(visual.get(), size, horizontal, vertical);
    }

    ScrollViewer::Size ScrollViewer::ArrangeOverride(Size const& size)
    {
        if (Template()) return ContentControl::ArrangeOverride(size);
        return arrange_content(visual.get(), size);
    }

    ScrollViewer::Size ScrollViewer::measure_content(Visual const& child, Size size, bool horizontal, bool vertical)
    {
        if (!child) return {};
        auto scale = ZoomFactor();
        viewport = { float(HorizontalOffset()) / scale, float(VerticalOffset()) / scale,
            size.Width / scale, size.Height / scale };
        child.Measure({ horizontal ? INFINITY : size.Width, vertical ? INFINITY : size.Height });
        auto desired = child.DesiredSize();
        return { std::min(size.Width, desired.Width * ZoomFactor()), std::min(size.Height, desired.Height * ZoomFactor()) };
    }

    ScrollViewer::Size ScrollViewer::arrange_content(Visual const& child, Size size)
    {
        auto extent = child ? child.DesiredSize() : Size{};
        auto scale = ZoomFactor();
        auto width = std::max(extent.Width * scale, size.Width);
        auto height = std::max(extent.Height * scale, size.Height);
        update(ViewportWidthDescriptor, Source::Inherited, box_value(double(size.Width)));
        update(ViewportHeightDescriptor, Source::Inherited, box_value(double(size.Height)));
        update(ExtentWidthDescriptor, Source::Inherited, box_value(double(width)));
        update(ExtentHeightDescriptor, Source::Inherited, box_value(double(height)));
        update(ScrollableWidthDescriptor, Source::Inherited, box_value(double(width - size.Width)));
        update(ScrollableHeightDescriptor, Source::Inherited, box_value(double(height - size.Height)));
        auto visibility = [](ScrollBarVisibility mode, double range)
        {
            return box_value(mode == ScrollBarVisibility::Visible || (mode == ScrollBarVisibility::Auto && range > 0)
                ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        };
        update(ComputedHorizontalScrollBarVisibilityDescriptor, Source::Inherited,
            visibility(HorizontalScrollBarVisibility(), ScrollableWidth()));
        update(ComputedVerticalScrollBarVisibilityDescriptor, Source::Inherited,
            visibility(VerticalScrollBarVisibility(), ScrollableHeight()));
        ChangeView(nullptr, nullptr, nullptr, true);
        if (child)
        {
            node(child).layoutScale = scale;
            child.Arrange({ -float(HorizontalOffset()), -float(VerticalOffset()), width / scale, height / scale });
        }
        return size;
    }

    bool ScrollViewer::ChangeView(Offset const& horizontal, Offset const& vertical, Zoom const& zoom, bool)
    {
        double x = horizontal ? horizontal.Value() : HorizontalOffset();
        double y = vertical ? vertical.Value() : VerticalOffset();
        float scale = zoom ? zoom.Value() : ZoomFactor();
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(scale) || scale <= 0 ||
            MinZoomFactor() <= 0 || MaxZoomFactor() < MinZoomFactor()) throw hresult_invalid_argument();
        scale = std::clamp(scale, MinZoomFactor(), MaxZoomFactor());
        auto ratio = scale / ZoomFactor();
        x = std::clamp(x, 0., std::max(0., ExtentWidth() * ratio - ViewportWidth()));
        y = std::clamp(y, 0., std::max(0., ExtentHeight() * ratio - ViewportHeight()));
        if (HorizontalOffset() == x && VerticalOffset() == y && ZoomFactor() == scale) return false;
        update(ZoomFactorDescriptor, Source::Inherited, box_value(scale));
        update(HorizontalOffsetDescriptor, Source::Inherited, box_value(x));
        update(VerticalOffsetDescriptor, Source::Inherited, box_value(y));
        using Args = Controls::ScrollViewerViewChangedEventArgs;
        raise<winrt::Windows::Foundation::EventHandler<Args>>(L"Microsoft.UI.Xaml.Controls.ScrollViewer.ViewChanged",
            self(), make<ScrollViewerViewChangedEventArgs>());
        return true;
    }

    void ScrollViewer::OnPointerWheelChanged(Input::PointerRoutedEventArgs const& args)
    {
        auto point = args.GetCurrentPoint(self());
        auto delta = point.Properties().MouseWheelDelta() * .4;
        if (point.Properties().IsHorizontalMouseWheel())
            args.Handled(ChangeView(HorizontalOffset() + delta, nullptr, nullptr));
        else args.Handled(ChangeView(nullptr, VerticalOffset() - delta, nullptr));
    }

    void ScrollViewer::RegisterAnchorCandidate(Visual const& child)
    {
        if (!child) throw hresult_invalid_argument();
        for (auto& weak : anchors) if (weak.get() == child) return;
        anchors.emplace_back(child);
    }

    void ScrollViewer::UnregisterAnchorCandidate(Visual const& child)
    {
        std::erase_if(anchors, [&](auto& weak) { auto value = weak.get(); return !value || value == child; });
    }

    ScrollViewer::Visual ScrollViewer::CurrentAnchor()
    {
        auto x = HorizontalAnchorRatio(), y = VerticalAnchorRatio();
        auto viewport = absolute();
        double best = INFINITY;
        Visual result{ nullptr };
        for (auto& weak : anchors)
        {
            auto child = weak.get();
            if (!child || child.Visibility() == Xaml::Visibility::Collapsed) continue;
            auto ancestor = node(child).visual_parent();
            while (ancestor && ancestor != self()) ancestor = node(ancestor).visual_parent();
            if (!ancestor) continue;
            auto rect = node(child).absolute();
            if (rect.X + rect.Width <= viewport.X || rect.X >= viewport.X + viewport.Width ||
                rect.Y + rect.Height <= viewport.Y || rect.Y >= viewport.Y + viewport.Height) continue;
            auto dx = std::isnan(x) ? 0. : rect.X - viewport.X + x * (rect.Width - viewport.Width);
            auto dy = std::isnan(y) ? 0. : rect.Y - viewport.Y + y * (rect.Height - viewport.Height);
            auto distance = std::hypot(dx, dy);
            if (distance < best) { best = distance; result = child; }
        }
        return result;
    }

    ScrollContentPresenter::Size ScrollContentPresenter::MeasureOverride(Size const& size)
    {
        if (auto view = owner.get())
            return get_self<ScrollViewer>(view)->measure_content(Content().try_as<Visual>(), size, horizontal, vertical);
        return ContentPresenter::MeasureOverride(size);
    }

    ScrollContentPresenter::Size ScrollContentPresenter::ArrangeOverride(Size const& size)
    {
        if (auto view = owner.get())
            return get_self<ScrollViewer>(view)->arrange_content(Content().try_as<Visual>(), size);
        return ContentPresenter::ArrangeOverride(size);
    }

    ScrollContentPresenter::Rect ScrollContentPresenter::MakeVisible(Visual const& visual, Rect const& rectangle)
    {
        if (!visual) throw hresult_invalid_argument();
        auto rect = visual.TransformToVisual(self()).TransformBounds(rectangle);
        if (auto view = owner.get())
        {
            auto dx = rect.X < 0 ? rect.X : std::max(0.f, rect.X + rect.Width - bounds.Width);
            auto dy = rect.Y < 0 ? rect.Y : std::max(0.f, rect.Y + rect.Height - bounds.Height);
            auto x = HorizontalOffset(), y = VerticalOffset();
            view.ChangeView(x + dx, y + dy, nullptr);
            rect.X -= float(HorizontalOffset() - x);
            rect.Y -= float(VerticalOffset() - y);
        }
        return rect;
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    void RangeBase::replaced(Property const& key, Object const& old, Object const& value)
    {
        Control::replaced(key, old, value);
        if (&key == &MinimumDescriptor) overridable().OnMinimumChanged(unbox_value<double>(old), Minimum());
        if (&key == &MaximumDescriptor) overridable().OnMaximumChanged(unbox_value<double>(old), Maximum());
        if (&key == &ValueDescriptor)
        {
            auto from = unbox_value<double>(old), to = unbox_value<double>(value);
            overridable().OnValueChanged(from, to);
            auto args = make_self<RangeBaseValueChangedEventArgs>(from, to);
            args->original.set(self());
            raise<Primitives::RangeBaseValueChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.Primitives.RangeBase.ValueChanged",
                self().as<Primitives::RangeBase>(), args.as<Primitives::RangeBaseValueChangedEventArgs>());
        }
    }
}
