// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollPresenterTestHooks/ScrollPresenterTestHooks.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollingAnchorRequestedEventArgs/ScrollingAnchorRequestedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollingBringingIntoViewEventArgs/ScrollingBringingIntoViewEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollingScrollCompletedEventArgs/ScrollingScrollCompletedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ScrollPresenterAutomationPeer/ScrollPresenterAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using Hooks = UI::Private::Controls::implementation::ScrollPresenterTestHooks;
    using Metrics = Automation::Peers::implementation::ScrollMetrics;
    using namespace winrt::Windows::Foundation::Collections;

    ScrollPresenter::ScrollPresenter()
    {
        auto watch = [weak = get_weak()](auto const& points)
        {
            points.VectorChanged([weak](auto&&, auto&&)
            {
                if (auto view = weak.get())
                {
                    view->snapDirty = true;
                    if (view->tracker) view->configure_snap_points();
                }
            });
            return points;
        };
        horizontalPoints = watch(single_threaded_observable_vector<Primitives::ScrollSnapPointBase>());
        verticalPoints = watch(single_threaded_observable_vector<Primitives::ScrollSnapPointBase>());
        zoomPoints = watch(single_threaded_observable_vector<Primitives::ZoomSnapPointBase>());
        BringIntoViewRequested([weak = get_weak()](auto&&, Xaml::BringIntoViewRequestedEventArgs const& args)
        {
            if (auto view = weak.get()) view->bring(args);
        });
    }

    ScrollPresenter::~ScrollPresenter()
    {
        if (tracker)
        {
            try { tracker.InteractionSources().RemoveAll(); }
            catch (hresult_error const&) { /* The island may already have closed. */ }
        }
    }

    ScrollPresenter::Peer ScrollPresenter::OnCreateAutomationPeer()
    {
        return make<Automation::Peers::implementation::ScrollPresenterAutomationPeer>(presenter());
    }

    void ScrollPresenter::replacing(Property const& key, Object const& old, Object const& value)
    {
        FrameworkElement::replacing(key, old, value);
        if (&key == &ContentDescriptor && value) validate_child(value.as<Visual>());
        if (&key == &MinZoomFactorDescriptor || &key == &MaxZoomFactorDescriptor)
            ValidateZoomFactoryBoundary(unbox_value<double>(value));
        if (&key == &HorizontalAnchorRatioDescriptor || &key == &VerticalAnchorRatioDescriptor)
            ValidateAnchorRatio(unbox_value<double>(value));
    }

    void ScrollPresenter::replaced(Property const& key, Object const& old, Object const& value)
    {
        mux::runtime::trace_control(*this, L"ScrollPresenter", L"OnPropertyChanged", true, key.name);
        FrameworkElement::replaced(key, old, value);
        if (&key == &ContentDescriptor)
        {
            selected = nullptr;
            if (old && tracker)
            {
                node(old.as<Visual>()).GetVisualInternal().StopAnimation(L"Offset");
                Hooks::expression(presenter(), false, L"Offset");
            }
            if (old) orphan(old.as<Visual>());
            if (value) adopt(value.as<Visual>());
            ready = false;
            if (tracker && value) start_expression(0);
        }
        if (&key == &HorizontalScrollModeDescriptor || &key == &VerticalScrollModeDescriptor ||
            &key == &ZoomModeDescriptor || &key == &HorizontalScrollRailModeDescriptor ||
            &key == &VerticalScrollRailModeDescriptor || &key == &HorizontalScrollChainModeDescriptor ||
            &key == &VerticalScrollChainModeDescriptor || &key == &ZoomChainModeDescriptor ||
            &key == &IgnoredInputKindsDescriptor || &key == &MinZoomFactorDescriptor || &key == &MaxZoomFactorDescriptor)
            refresh();
    }

    ScrollPresenter::Visuals ScrollPresenter::children()
    {
        if (auto child = Content()) return { child };
        return {};
    }

    void ScrollPresenter::paint(Surface& surface, Rect const& rect, double opacity)
    {
        surface.fill(rect, Background(), opacity);
    }

    ScrollPresenter::Size ScrollPresenter::MeasureOverride(Size const& size)
    {
        mux::runtime::trace_control(*this, L"ScrollPresenter", L"MeasureOverride");
        RegisterAsScrollPort(self());
        auto child = Content();
        if (!child) return {};
        using AxisMode = ScrollingContentOrientation;
        auto orientation = ContentOrientation();
        child.Measure({ orientation == AxisMode::Horizontal || orientation == AxisMode::Both ? INFINITY : size.Width,
            orientation == AxisMode::Vertical || orientation == AxisMode::Both ? INFINITY : size.Height });
        auto desired = child.DesiredSize();
        return { std::min(size.Width, desired.Width), std::min(size.Height, desired.Height) };
    }

    void ScrollPresenter::arrange_child(Visual const& child)
    {
        node(child).layoutScale = zoom;
        child.Arrange({ -float(x), -float(y), extent.Width, extent.Height });
    }

    ScrollPresenter::Size ScrollPresenter::ArrangeOverride(Size const& size)
    {
        mux::runtime::trace_control(*this, L"ScrollPresenter", L"ArrangeOverride", true);
        auto child = Content();
        auto before = Metrics::read(presenter());
        auto desired = child ? child.DesiredSize() : Size{};
        if (auto fe = child.try_as<Element>())
        {
            if (fe.HorizontalAlignment() == Xaml::HorizontalAlignment::Stretch && std::isnan(fe.Width()))
                desired.Width = std::max(desired.Width, std::min(size.Width, float(fe.MaxWidth())));
            if (fe.VerticalAlignment() == Xaml::VerticalAlignment::Stretch && std::isnan(fe.Height()))
                desired.Height = std::max(desired.Height, std::min(size.Height, float(fe.MaxHeight())));
        }
        bool changed = desired != extent;
        if (viewport != size || changed) snapDirty = true;
        extent = desired;
        viewport = size;
        auto oldX = x, oldY = y;
        if (child)
        {
            arrange_child(child);
            auto anchor = selected.get();
            if (anchor && state == Interaction::Idle)
            {
                auto rect = anchor.TransformToVisual(child).TransformBounds({ 0, 0, node(anchor).bounds.Width, node(anchor).bounds.Height });
                auto shift = [](double ratio, double delta, double resize)
                {
                    return std::isnan(ratio) ? 0. : delta + ratio * resize;
                };
                x += zoom * shift(HorizontalAnchorRatio(), rect.X - previousAnchor.X, rect.Width - previousAnchor.Width);
                y += zoom * shift(VerticalAnchorRatio(), rect.Y - previousAnchor.Y, rect.Height - previousAnchor.Height);
            }
            if (HorizontalAnchorRatio() == 1 && x >= before.width && ready) x = ScrollableWidth();
            if (VerticalAnchorRatio() == 1 && y >= before.height && ready) y = ScrollableHeight();
        }
        x = std::clamp(x, 0., ScrollableWidth());
        y = std::clamp(y, 0., ScrollableHeight());
        if (oldX != x || oldY != y)
        {
            if (child) arrange_child(child);
            if (tracker) tracker.TryUpdatePosition({ float(x), float(y), 0 });
        }
        ready = !!child;
        refresh();
        if (child)
        {
            auto anchor = CurrentAnchor();
            selected = anchor;
            Hooks::anchor(presenter(), anchor, x + HorizontalAnchorRatio() * viewport.Width,
                y + VerticalAnchorRatio() * viewport.Height);
            if (anchor)
                previousAnchor = anchor.TransformToVisual(child).TransformBounds({ 0, 0, node(anchor).bounds.Width, node(anchor).bounds.Height });
        }
        before.notify(peer.get(), Metrics::read(presenter()));
        if (changed) emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.ExtentChanged", Object{ nullptr });
        if (oldX != x || oldY != y) emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.ViewChanged", Object{ nullptr });
        if (ready)
        {
            auto work = std::exchange(deferred, {});
            for (auto& action : work) action();
        }
        return size;
    }

    void ScrollPresenter::refresh()
    {
        auto computed = [&](ScrollingScrollMode mode, double range)
        {
            if (mode != ScrollingScrollMode::Auto) return mode;
            return range > 0 || ZoomMode() == ScrollingZoomMode::Enabled ?
                ScrollingScrollMode::Enabled : ScrollingScrollMode::Disabled;
        };
        update(ComputedHorizontalScrollModeDescriptor, Source::Inherited, box_value(computed(HorizontalScrollMode(), ScrollableWidth())));
        update(ComputedVerticalScrollModeDescriptor, Source::Inherited, box_value(computed(VerticalScrollMode(), ScrollableHeight())));
        if (sources)
        {
            sources.InsertVector2(L"Extent", { extent.Width, extent.Height });
            sources.InsertVector2(L"Viewport", { viewport.Width, viewport.Height });
            sources.InsertVector2(L"Offset", layoutOffset);
            sources.InsertVector2(L"Position", { float(x), float(y) });
            sources.InsertVector2(L"MinPosition", Hooks::GetMinPosition(presenter()));
            sources.InsertVector2(L"MaxPosition", Hooks::GetMaxPosition(presenter()));
            sources.InsertScalar(L"ZoomFactor", zoom);
        }
        if (tracker) sync_tracker();
        sync_controls();
    }

    ScrollPresenter::Sources ScrollPresenter::ExpressionAnimationSources()
    {
        if (!sources)
        {
            sources = GetVisualInternal().Compositor().CreatePropertySet();
            refresh();
        }
        return sources;
    }

    void ScrollPresenter::apply(double left, double top, float factor)
    {
        auto before = Metrics::read(presenter());
        auto previous = zoom;
        zoom = factor;
        auto nextX = std::clamp(left, 0., ScrollableWidth());
        auto nextY = std::clamp(top, 0., ScrollableHeight());
        if (x == nextX && y == nextY && zoom == previous) return;
        x = nextX;
        y = nextY;
        if (zoom != previous) snapDirty = true;
        refresh();
        InvalidateArrange();
        before.notify(peer.get(), Metrics::read(presenter()));
        emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.ViewChanged", Object{ nullptr });
    }

    void ScrollPresenter::RegisterAnchorCandidate(Visual const& value)
    {
        mux::runtime::trace_control(*this, L"ScrollPresenter", L"RegisterAnchorCandidate");
        if (!value) throw hresult_invalid_argument();
        for (auto& candidate : anchors) if (candidate.get() == value) return;
        anchors.emplace_back(value);
    }

    void ScrollPresenter::UnregisterAnchorCandidate(Visual const& value)
    {
        mux::runtime::trace_control(*this, L"ScrollPresenter", L"UnregisterAnchorCandidate");
        std::erase_if(anchors, [&](auto& item) { return !item.get() || item.get() == value; });
        if (selected.get() == value) selected = nullptr;
    }

    ScrollPresenter::Visual ScrollPresenter::CurrentAnchor()
    {
        auto child = Content();
        auto ax = HorizontalAnchorRatio(), ay = VerticalAnchorRatio();
        if (!child || (std::isnan(ax) && std::isnan(ay))) return nullptr;
        auto candidates = single_threaded_vector<Visual>();
        for (auto& item : anchors) if (auto candidate = item.get()) candidates.Append(candidate);
        auto args = make<Controls::implementation::ScrollingAnchorRequestedEventArgs>(child, candidates);
        emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.AnchorRequested", args);
        if (auto chosen = args.AnchorElement()) return chosen;
        double best = INFINITY;
        Visual result{ nullptr };
        for (auto candidate : candidates)
        {
            if (!candidate || candidate.Visibility() != Xaml::Visibility::Visible) continue;
            auto ancestor = candidate;
            while (ancestor && ancestor != child) ancestor = node(ancestor).visual_parent();
            if (!ancestor) continue;
            auto bounds = node(candidate).bounds;
            auto rect = candidate.TransformToVisual(self()).TransformBounds({ 0, 0, bounds.Width, bounds.Height });
            if (rect.X + rect.Width <= 0 || rect.Y + rect.Height <= 0 || rect.X >= viewport.Width || rect.Y >= viewport.Height) continue;
            auto dx = std::isnan(ax) ? 0. : rect.X + ax * (rect.Width - viewport.Width);
            auto dy = std::isnan(ay) ? 0. : rect.Y + ay * (rect.Height - viewport.Height);
            auto distance = std::hypot(dx, dy);
            if (distance < best) { best = distance; result = candidate; }
        }
        return result;
    }

    void ScrollPresenter::bring(Xaml::BringIntoViewRequestedEventArgs const& args)
    {
        auto target = args.TargetElement();
        auto child = Content();
        if (args.Handled() || !child || !target || target == self()) return;
        auto ancestor = target;
        while (ancestor && ancestor != child) ancestor = node(ancestor).visual_parent();
        if (!ancestor) return;
        auto rect = target.TransformToVisual(self()).TransformBounds(args.TargetRect());
        auto shift = [](double start, double length, double page, double ratio)
        {
            if (!std::isnan(ratio)) return start + (length - page) * ratio;
            auto end = start + length - page;
            return start < 0 && end < 0 ? std::max(start, end) : start > 0 && end > 0 ? std::min(start, end) : 0.;
        };
        auto left = std::clamp(x + shift(rect.X, rect.Width, viewport.Width, args.HorizontalAlignmentRatio()) -
            args.HorizontalOffset(), 0., ScrollableWidth());
        auto top = std::clamp(y + shift(rect.Y, rect.Height, viewport.Height, args.VerticalAlignmentRatio()) -
            args.VerticalOffset(), 0., ScrollableHeight());
        auto id = next_id();
        auto request = make<Controls::implementation::ScrollingBringingIntoViewEventArgs>(id, args, left, top);
        emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.BringingIntoView", request);
        if (request.Cancel())
        {
            emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.ScrollCompleted",
                make<Controls::implementation::ScrollingScrollCompletedEventArgs>(id));
            return;
        }
        rect.X -= float(left - x);
        rect.Y -= float(top - y);
        args.TargetElement(self());
        args.TargetRect(rect);
        args.HorizontalOffset(0);
        args.VerticalOffset(0);
        scroll(left, top, ScrollingScrollOptions(args.AnimationDesired() ? ScrollingAnimationMode::Auto :
            ScrollingAnimationMode::Disabled, request.SnapPointsMode()), nullptr, id);
    }
}
