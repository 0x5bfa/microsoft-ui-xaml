// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollPresenterTestHooks/ScrollPresenterTestHooks.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollPresenterTestHooksAnchorEvaluatedEventArgs/ScrollPresenterTestHooksAnchorEvaluatedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs/ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollPresenterTestHooksInteractionSourcesChangedEventArgs/ScrollPresenterTestHooksInteractionSourcesChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollingScrollCompletedEventArgs/ScrollingScrollCompletedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollingZoomCompletedEventArgs/ScrollingZoomCompletedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/SnapPointBase/SnapPointBase.mux.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    using Hooks = ScrollPresenterTestHooks;
    using SnapBase = Xaml::Controls::Primitives::implementation::SnapPointBase;

    void Hooks::anchor(View const& view, Xaml::UIElement const& element, double x, double y)
    {
        if (reportAnchor && onAnchorEvaluated)
            onAnchorEvaluated(view, make<ScrollPresenterTestHooksAnchorEvaluatedEventArgs>(element, x, y));
    }

    void Hooks::sources(View const& view)
    {
        if (reportInteractionSources && onInteractionSourcesChanged)
            onInteractionSourcesChanged(view, make<ScrollPresenterTestHooksInteractionSourcesChangedEventArgs>(
                get_self<Presenter>(view)->tracker.InteractionSources()));
    }

    void Hooks::expression(View const& view, bool started, hstring const& name)
    {
        if (reportExpressionAnimationStatus && onExpressionAnimationStatusChanged)
            onExpressionAnimationStatusChanged(view, make<ScrollPresenterTestHooksExpressionAnimationStatusChangedEventArgs>(started, name));
    }

    Hooks::Color Hooks::GetSnapPointVisualizationColor(Snap const& point)
    {
        return point ? get_self<SnapBase>(point)->color : Color{};
    }

    void Hooks::SetSnapPointVisualizationColor(Snap const& point, Color const& value)
    {
        if (point) get_self<SnapBase>(point)->color = value;
    }

    void Hooks::SetContentLayoutOffsetX(View const& view, float value)
    {
        if (!view) return;
        auto control = get_self<Presenter>(view);
        auto& offset = control->layoutOffset.x;
        if (offset == value) return;
        auto delta = std::exchange(offset, value) - value;
        control->apply(control->x + delta, control->y, control->zoom);
        control->refresh();
        control->InvalidateArrange();
        onContentLayoutOffsetXChanged(view, nullptr);
    }

    void Hooks::SetContentLayoutOffsetY(View const& view, float value)
    {
        if (!view) return;
        auto control = get_self<Presenter>(view);
        auto& offset = control->layoutOffset.y;
        if (offset == value) return;
        auto delta = std::exchange(offset, value) - value;
        control->apply(control->x, control->y + delta, control->zoom);
        control->refresh();
        control->InvalidateArrange();
        onContentLayoutOffsetYChanged(view, nullptr);
    }

    hstring Hooks::GetTransformExpressionAnimationExpression(View const& view)
    {
        return view ? get_self<Presenter>(view)->expressions[0] : hstring{};
    }

    void Hooks::SetTransformExpressionAnimationExpression(View const& view, hstring const& expression)
    {
        if (!view) return;
        auto control = get_self<Presenter>(view);
        control->ensure_tracker();
        control->expressions[0] = expression;
        control->start_expression(0);
    }

    hstring Hooks::GetMinPositionExpressionAnimationExpression(View const& view)
    {
        return view ? get_self<Presenter>(view)->expressions[1] : hstring{};
    }

    void Hooks::SetMinPositionExpressionAnimationExpression(View const& view, hstring const& expression)
    {
        if (!view) return;
        auto control = get_self<Presenter>(view);
        control->ensure_tracker();
        control->expressions[1] = expression;
        control->start_expression(1);
    }

    hstring Hooks::GetMaxPositionExpressionAnimationExpression(View const& view)
    {
        return view ? get_self<Presenter>(view)->expressions[2] : hstring{};
    }

    void Hooks::SetMaxPositionExpressionAnimationExpression(View const& view, hstring const& expression)
    {
        if (!view) return;
        auto control = get_self<Presenter>(view);
        control->ensure_tracker();
        control->expressions[2] = expression;
        control->start_expression(2);
    }

    Hooks::Point Hooks::GetArrangeRenderSizesDelta(View const& view)
    {
        if (!view || !view.Content()) return {};
        auto child = view.Content();
        auto size = child.RenderSize();
        double dx = view.ExtentWidth() - size.Width, dy = view.ExtentHeight() - size.Height;
        if (auto element = child.try_as<Xaml::FrameworkElement>())
        {
            auto margin = element.Margin();
            auto h = element.HorizontalAlignment();
            auto v = element.VerticalAlignment();
            dx = h == Xaml::HorizontalAlignment::Left ? 0 : dx - margin.Left - margin.Right;
            dy = v == Xaml::VerticalAlignment::Top ? 0 : dy - margin.Top - margin.Bottom;
            if (h == Xaml::HorizontalAlignment::Center || h == Xaml::HorizontalAlignment::Stretch) dx /= 2;
            if (v == Xaml::VerticalAlignment::Center || v == Xaml::VerticalAlignment::Stretch) dy /= 2;
            dx += margin.Left;
            dy += margin.Top;
        }
        return { float(dx), float(dy) };
    }

    Hooks::Point Hooks::GetPosition(View const& view)
    {
        if (!view) return {};
        auto tracker = get_self<Presenter>(view)->tracker;
        if (!tracker) return {};
        auto p = tracker.Position();
        return { p.x, p.y };
    }

    Hooks::Point Hooks::GetMinPosition(View const& view)
    {
        if (!view) return {};
        auto value = get_self<Presenter>(view)->limits[0];
        return { std::isnan(value.x) ? 0.f : value.x,
            std::isnan(value.y) ? 0.f : value.y };
    }

    void Hooks::SetMinPosition(View const& view, Point const& value)
    {
        if (!view) return;
        auto control = get_self<Presenter>(view);
        control->ensure_tracker();
        control->limits[0] = value;
        control->start_expression(1);
        control->refresh();
    }

    Hooks::Point Hooks::GetMaxPosition(View const& view)
    {
        if (!view) return {};
        auto value = get_self<Presenter>(view)->limits[1];
        return { std::isnan(value.x) ? float(view.ScrollableWidth()) : value.x,
            std::isnan(value.y) ? float(view.ScrollableHeight()) : value.y };
    }

    void Hooks::SetMaxPosition(View const& view, Point const& value)
    {
        if (!view) return;
        auto control = get_self<Presenter>(view);
        control->ensure_tracker();
        control->limits[1] = value;
        control->start_expression(2);
        control->refresh();
    }

    Hooks::Result Hooks::GetScrollCompletedResult(Xaml::Controls::ScrollingScrollCompletedEventArgs const& args)
    {
        return args ? get_self<Xaml::Controls::implementation::ScrollingScrollCompletedEventArgs>(args)->result : Result::Completed;
    }

    Hooks::Result Hooks::GetZoomCompletedResult(Xaml::Controls::ScrollingZoomCompletedEventArgs const& args)
    {
        return args ? get_self<Xaml::Controls::implementation::ScrollingZoomCompletedEventArgs>(args)->result : Result::Completed;
    }
}
