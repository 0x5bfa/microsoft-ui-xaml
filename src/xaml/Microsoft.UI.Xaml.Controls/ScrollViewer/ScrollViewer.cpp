// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_SCROLLVIEWERINPUT)
    ScrollViewer::~ScrollViewer()
    {
        release_input();
    }

    void ScrollViewer::changing_root(bool connected)
    {
        ContentControl::changing_root(connected);
        if (connected) return;
        bool active = manipulating();
        bool intermediate = active || timer || dragStart[0] || dragStart[1];
        release_input();
        if (intermediate)
        {
            auto view = self().as<Controls::ScrollViewer>();
            using Changed = Controls::ScrollViewerViewChangedEventArgs;
            raise<winrt::Windows::Foundation::EventHandler<Changed>>(L"Microsoft.UI.Xaml.Controls.ScrollViewer.ViewChanged",
                view, make<ScrollViewerViewChangedEventArgs>(false));
            if (active)
                raise<winrt::Windows::Foundation::EventHandler<Object>>(
                    L"Microsoft.UI.Xaml.Controls.ScrollViewer.DirectManipulationCompleted", view, Object{ nullptr });
        }
    }

    void ScrollViewer::release_input() noexcept
    {
        // Tracker callbacks can outlive their island. Disconnect the old owner
        // before another root can provide a visual for the same ScrollViewer.
        if (interaction) get_self<Interaction>(interaction)->detach();
        try
        {
            if (timer) timer.Stop();
            if (tracker) tracker.InteractionSources().RemoveAll();
        }
        catch (hresult_error const&) { /* The island may already be closed. */ }
        timer = nullptr;
        input = nullptr;
        tracker = nullptr;
        interaction = nullptr;
        directOrigin = nullptr;
        boundsData = nullptr;
        dragStart[0].reset();
        dragStart[1].reset();
    }

    void ScrollViewer::sync_input()
    {
        if (!tracker)
        {
            auto site = host();
            if (!site || !site->composition || !Content()) return;
            auto visual = GetVisualInternal();
            auto compositor = visual.Compositor();
            auto controller = make_self<Interaction>(get_weak());
            auto value = InteractionTracker::CreateWithOwner(compositor, controller.as<IInteractionTrackerOwner>());
            auto source = VisualInteractionSource::Create(visual);
            source.ManipulationRedirectionMode(VisualInteractionSourceRedirectionMode::CapableTouchpadOnly);
            value.InteractionSources().Add(source);
            auto data = compositor.CreatePropertySet();
            data.InsertVector2(L"Extent", {});
            data.InsertVector2(L"Viewport", {});
            auto expression = compositor.CreateExpressionAnimation(
                L"Vector3(Max(0.0, data.Extent.X * this.Target.Scale - data.Viewport.X), "
                L"Max(0.0, data.Extent.Y * this.Target.Scale - data.Viewport.Y), 0.0)");
            expression.SetReferenceParameter(L"data", data);
            value.StartAnimation(L"MaxPosition", expression);
            input = source;
            boundsData = data;
            interaction = controller.as<IInteractionTrackerOwner>();
            tracker = value;
        }

        boundsData.InsertVector2(L"Extent", { float(ExtentWidth() / ZoomFactor()), float(ExtentHeight() / ZoomFactor()) });
        boundsData.InsertVector2(L"Viewport", { float(ViewportWidth()), float(ViewportHeight()) });
        if (MinZoomFactor() > tracker.MaxScale()) tracker.MaxScale(MaxZoomFactor());
        if (MinZoomFactor() != tracker.MinScale()) tracker.MinScale(MinZoomFactor());
        if (MaxZoomFactor() != tracker.MaxScale()) tracker.MaxScale(MaxZoomFactor());

        using Mode = InteractionSourceMode;
        using Chain = InteractionChainingMode;
        auto enabled = IsEnabled() && Content();
        auto scroll = IsScrollInertiaEnabled() ? Mode::EnabledWithInertia : Mode::EnabledWithoutInertia;
        auto zoom = IsZoomInertiaEnabled() ? Mode::EnabledWithInertia : Mode::EnabledWithoutInertia;
        input.IsPositionXRailsEnabled(IsHorizontalRailEnabled());
        input.IsPositionYRailsEnabled(IsVerticalRailEnabled());
        input.PositionXChainingMode(IsHorizontalScrollChainingEnabled() ? Chain::Auto : Chain::Never);
        input.PositionYChainingMode(IsVerticalScrollChainingEnabled() ? Chain::Auto : Chain::Never);
        input.ScaleChainingMode(IsZoomChainingEnabled() ? Chain::Auto : Chain::Never);
        input.PositionXSourceMode(enabled && HorizontalScrollMode() != ScrollMode::Disabled &&
            HorizontalScrollBarVisibility() != ScrollBarVisibility::Disabled ? scroll : Mode::Disabled);
        input.PositionYSourceMode(enabled && VerticalScrollMode() != ScrollMode::Disabled &&
            VerticalScrollBarVisibility() != ScrollBarVisibility::Disabled ? scroll : Mode::Disabled);
        input.ScaleSourceMode(enabled && ZoomMode() == Controls::ZoomMode::Enabled ? zoom : Mode::Disabled);

        // Do not send layout changes caused by the gesture back to the tracker.
        if (manipulating()) return;
        auto offset = tracker.Position();
        if (ZoomFactor() != tracker.Scale()) tracker.TryUpdateScale(ZoomFactor(), {});
        if (offset.x != float(HorizontalOffset()) || offset.y != float(VerticalOffset()))
            tracker.TryUpdatePosition({ float(HorizontalOffset()), float(VerticalOffset()), 0 });
    }

    bool ScrollViewer::manipulating()
    {
        return directOrigin || (interaction && get_self<Interaction>(interaction)->origin);
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsRepeater/AnchorRequestedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewerView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewerViewChangingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ScrollViewerAutomationPeer/ScrollViewerAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentControl/ContentControl.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ContentPresenter/ContentPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/RangeBase/RangeBase.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/RangeBase/RangeBaseValueChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollContentPresenter/ScrollContentPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewerViewChangedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    using ScrollMetrics = Automation::Peers::implementation::ScrollMetrics;

    ScrollViewer::Peer ScrollViewer::OnCreateAutomationPeer()
    {
        return make<Automation::Peers::implementation::ScrollViewerAutomationPeer>(self().as<Controls::ScrollViewer>());
    }

    ScrollViewer::Object ScrollViewer::initial(Property const& key)
    {
        if (&key != &ZoomSnapPointsDescriptor) return ContentControl::initial(key);
        if (!zoomPoints) zoomPoints = single_threaded_observable_vector<float>();
        return zoomPoints;
    }

    void ScrollViewer::OnApplyTemplate()
    {
        if (auto old = presenter.get()) old.ScrollOwner(nullptr);
        auto attach = [&](bool horizontal, weak_ref<Bar>& target, Bar::Scroll_revoker& token)
        {
            token.revoke();
            auto bar = GetTemplateChild(horizontal ? L"HorizontalScrollBar" : L"VerticalScrollBar").try_as<Bar>();
            target = bar;
            if (!bar) return;
            bar.Orientation(horizontal ? Orientation::Horizontal : Orientation::Vertical);
            token = bar.Scroll(auto_revoke, [weak = get_weak(), horizontal](auto&&, Primitives::ScrollEventArgs const& args)
            {
                if (auto view = weak.get()) view->from_bar(horizontal, args);
            });
        };
        attach(true, xBar, xScroll);
        attach(false, yBar, yScroll);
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
        RegisterAsScrollPort(self());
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
        auto before = ScrollMetrics::read(self().as<Controls::ScrollViewer>());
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
        before.notify(peer.get(), ScrollMetrics::read(self().as<Controls::ScrollViewer>()));
        auto x = HorizontalOffset(), y = VerticalOffset();
        auto ratioX = HorizontalAnchorRatio(), ratioY = VerticalAnchorRatio();
        bool track = child && !timer && !manipulating() && before.viewportWidth > 0 && before.viewportHeight > 0;
        if (track && ratioX == 1 && x >= before.width) x = ScrollableWidth();
        if (track && ratioY == 1 && y >= before.height) y = ScrollableHeight();
        Visual anchor{ nullptr };
        if (track && (!anchors.empty() || has_handler(L"Microsoft.UI.Xaml.Controls.ScrollViewer.AnchorRequested")))
            anchor = CurrentAnchor();
        auto boundsInContent = [&]
        {
            auto rect = node(anchor).bounds;
            return anchor.TransformToVisual(child).TransformBounds({ 0, 0, rect.Width, rect.Height });
        };
        auto isCandidate = [&]
        {
            for (auto current = anchor; current; current = node(current).visual_parent())
            {
                if (current.Visibility() != Xaml::Visibility::Visible) return false;
                if (current == child) return true;
            }
            return false;
        };
        auto arrange = [&]
        {
            node(child).layoutScale = scale;
            child.Arrange({ -float(HorizontalOffset()), -float(VerticalOffset()), width / scale, height / scale });
        };
        // Measure the anchor relative to the content so a requested scroll or
        // zoom cannot itself be mistaken for movement of the anchored item.
        bool anchored = anchor && isCandidate();
        if (anchored)
        {
            auto old = boundsInContent();
            arrange();
            if (isCandidate())
            {
                auto next = boundsInContent();
                if (!std::isnan(ratioX) && !(ratioX == 1 && before.horizontal >= before.width))
                    x += scale * (next.X - old.X + ratioX * (next.Width - old.Width)) +
                        ratioX * (before.viewportWidth - size.Width);
                if (!std::isnan(ratioY) && !(ratioY == 1 && before.vertical >= before.height))
                    y += scale * (next.Y - old.Y + ratioY * (next.Height - old.Height)) +
                        ratioY * (before.viewportHeight - size.Height);
            }
        }
        auto moved = ChangeView(x != HorizontalOffset() ? Offset{ x } : nullptr,
            y != VerticalOffset() ? Offset{ y } : nullptr, nullptr, true);
        sync_bars();
        if (child && (!anchored || moved)) arrange();
        sync_input();
        return size;
    }

    bool ScrollViewer::ChangeView(Offset const& horizontal, Offset const& vertical, Zoom const& zoom, bool disableAnimation)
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
        if (horizontal || vertical || zoom)
        {
            if (timer) timer.Stop();
            timer = nullptr;
        }
        if (HorizontalOffset() == x && VerticalOffset() == y && ZoomFactor() == scale) return false;
        auto target = make<ScrollViewerView>(x, y, scale);
        if (!disableAnimation && IsLoaded() && DispatcherQueue())
        {
            auto from = make<ScrollViewerView>(HorizontalOffset(), VerticalOffset(), ZoomFactor());
            timer = DispatcherQueue().CreateTimer();
            timer.Interval(std::chrono::milliseconds(16));
            timer.IsRepeating(true);
            timer.Tick([weak = get_weak(), target, from, start = std::chrono::steady_clock::now()]
                (UI::Dispatching::DispatcherQueueTimer const& tick, auto&&)
            {
                auto view = weak.get();
                if (!view || view->timer != tick) { tick.Stop(); return; }
                auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                if (elapsed >= .25)
                {
                    tick.Stop();
                    view->timer = nullptr;
                    view->apply(target, target, false, false);
                    return;
                }
                auto t = 1. - std::pow(1. - elapsed / .25, 3.);
                view->apply(make<ScrollViewerView>(
                    std::lerp(from.HorizontalOffset(), target.HorizontalOffset(), t),
                    std::lerp(from.VerticalOffset(), target.VerticalOffset(), t),
                    std::lerp(from.ZoomFactor(), target.ZoomFactor(), float(t))), target, true, false);
            });
            timer.Start();
        }
        else apply(target, target, false, false);
        return true;
    }

    void ScrollViewer::apply(View const& next, View const& target, bool intermediate, bool inertia)
    {
        auto view = self().as<Controls::ScrollViewer>();
        auto before = ScrollMetrics::read(view);
        using Changing = Controls::ScrollViewerViewChangingEventArgs;
        raise<winrt::Windows::Foundation::EventHandler<Changing>>(L"Microsoft.UI.Xaml.Controls.ScrollViewer.ViewChanging",
            view, make<ScrollViewerViewChangingEventArgs>(next, target, inertia));
        update(ZoomFactorDescriptor, Source::Inherited, box_value(next.ZoomFactor()));
        update(HorizontalOffsetDescriptor, Source::Inherited, box_value(next.HorizontalOffset()));
        update(VerticalOffsetDescriptor, Source::Inherited, box_value(next.VerticalOffset()));
        sync_bars();
        before.notify(peer.get(), ScrollMetrics::read(view));
        using Changed = Controls::ScrollViewerViewChangedEventArgs;
        raise<winrt::Windows::Foundation::EventHandler<Changed>>(L"Microsoft.UI.Xaml.Controls.ScrollViewer.ViewChanged",
            view, make<ScrollViewerViewChangedEventArgs>(intermediate));
    }

    void ScrollViewer::sync_bars()
    {
        auto sync = [](Bar const& bar, double range, double offset, double page, Xaml::Visibility state)
        {
            if (!bar) return;
            bar.Maximum(range);
            bar.Value(offset);
            bar.ViewportSize(page);
            bar.LargeChange(page);
            bar.SmallChange(16);
            bar.Visibility(state);
        };
        sync(xBar.get(), ScrollableWidth(), HorizontalOffset(), ViewportWidth(), ComputedHorizontalScrollBarVisibility());
        sync(yBar.get(), ScrollableHeight(), VerticalOffset(), ViewportHeight(), ComputedVerticalScrollBarVisibility());
    }

    void ScrollViewer::from_bar(bool horizontal, Primitives::ScrollEventArgs const& args)
    {
        auto& origin = dragStart[horizontal ? 0 : 1];
        if (args.ScrollEventType() == Primitives::ScrollEventType::ThumbTrack)
        {
            if (IsDeferredScrollingEnabled()) return;
            if (!origin) origin = horizontal ? HorizontalOffset() : VerticalOffset();
            if (timer) timer.Stop();
            timer = nullptr;
            auto next = make<ScrollViewerView>(horizontal ? args.NewValue() : HorizontalOffset(),
                horizontal ? VerticalOffset() : args.NewValue(), ZoomFactor());
            apply(next, next, true, false);
            return;
        }
        auto start = std::exchange(origin, std::nullopt);
        auto value = snap(horizontal, args.NewValue(), start);
        bool moved = horizontal ? ChangeView(value, nullptr, nullptr, true) : ChangeView(nullptr, value, nullptr, true);
        // EndScroll closes the sequence even if the last ThumbTrack reached the final offset.
        if (start && !moved)
        {
            auto view = make<ScrollViewerView>(HorizontalOffset(), VerticalOffset(), ZoomFactor());
            apply(view, view, false, false);
        }
    }

    double ScrollViewer::snap(bool horizontal, double position, std::optional<double> origin, float scale)
    {
        if (!scale) scale = ZoomFactor();
        auto mode = horizontal ? HorizontalSnapPointsType() : VerticalSnapPointsType();
        auto info = Content().try_as<Primitives::IScrollSnapPointsInfo>();
        if (mode == SnapPointsType::None || !info) return position;
        auto axis = horizontal ? Orientation::Horizontal : Orientation::Vertical;
        auto alignment = horizontal ? HorizontalSnapPointsAlignment() : VerticalSnapPointsAlignment();
        auto length = horizontal ? ViewportWidth() : ViewportHeight();
        auto current = origin.value_or(horizontal ? HorizontalOffset() : VerticalOffset());
        auto shift = alignment == Primitives::SnapPointsAlignment::Far ? length :
            alignment == Primitives::SnapPointsAlignment::Center ? length / 2 : 0.;
        auto single = mode == SnapPointsType::MandatorySingle || mode == SnapPointsType::OptionalSingle;
        double best = INFINITY, result = position;
        auto consider = [&](double value)
        {
            auto point = value * scale - shift;
            if (single && (point - current) * (position - current) <= 0) return;
            auto distance = std::abs(point - (single ? current : position));
            if (distance < best) { best = distance; result = point; }
        };
        if (horizontal ? info.AreHorizontalSnapPointsRegular() : info.AreVerticalSnapPointsRegular())
        {
            float first{};
            auto interval = info.GetRegularSnapPoints(axis, alignment, first);
            if (interval > 0)
            {
                auto index = std::floor((((single ? current : position) + shift) / scale - first) / interval);
                for (int i = -1; i <= 1; ++i) consider(first + std::max(0., index + i) * interval);
            }
        }
        else if (auto points = info.GetIrregularSnapPoints(axis, alignment))
            for (auto value : points) consider(value);
        if ((mode == SnapPointsType::Optional || mode == SnapPointsType::OptionalSingle) &&
            std::abs(position - result) > length * .1) return position;
        return result;
    }

    float ScrollViewer::snap_zoom(float factor, float origin)
    {
        auto mode = ZoomSnapPointsType();
        if (mode == SnapPointsType::None || factor == origin) return factor;
        auto single = mode == SnapPointsType::MandatorySingle || mode == SnapPointsType::OptionalSingle;
        float distance = INFINITY, result = factor;
        for (auto point : ZoomSnapPoints())
        {
            if (point < MinZoomFactor() || point > MaxZoomFactor()) continue;
            if (single && (point - origin) * (factor - origin) <= 0) continue;
            auto delta = std::abs(point - (single ? origin : factor));
            if (delta < distance) { result = point; distance = delta; }
        }
        if ((mode == SnapPointsType::Optional || mode == SnapPointsType::OptionalSingle) &&
            std::abs(factor - result) > factor * .1f) return factor;
        return result;
    }

    bool ScrollViewer::zoom_at(float factor, double x, double y)
    {
        factor = std::clamp(snap_zoom(factor, ZoomFactor()), MinZoomFactor(), MaxZoomFactor());
        auto ratio = factor / ZoomFactor();
        return ChangeView((HorizontalOffset() + x) * ratio - x, (VerticalOffset() + y) * ratio - y, factor, true);
    }

    void ScrollViewer::OnPointerWheelChanged(Input::PointerRoutedEventArgs const& args)
    {
        if (!IsEnabled()) return;
        auto point = args.GetCurrentPoint(self());
        auto delta = point.Properties().MouseWheelDelta() * .4;
        if ((args.KeyModifiers() & Modifiers::Control) != Modifiers::None)
        {
            if (ZoomMode() != Controls::ZoomMode::Enabled) return;
            auto p = point.Position();
            args.Handled(zoom_at(ZoomFactor() * float(std::pow(1.1, delta / 48.)), p.X, p.Y) || !IsZoomChainingEnabled());
            return;
        }
        bool horizontal = point.Properties().IsHorizontalMouseWheel();
        if (!horizontal && ((args.KeyModifiers() & Modifiers::Shift) != Modifiers::None || !ScrollableHeight()))
        {
            horizontal = true;
            delta = -delta;
        }
        if (horizontal && HorizontalScrollMode() != ScrollMode::Disabled)
            args.Handled(ChangeView(snap(true, HorizontalOffset() + delta), nullptr, nullptr, true) ||
                !IsHorizontalScrollChainingEnabled());
        else if (!horizontal && VerticalScrollMode() != ScrollMode::Disabled)
            args.Handled(ChangeView(nullptr, snap(false, VerticalOffset() - delta), nullptr, true) ||
                !IsVerticalScrollChainingEnabled());
    }

    void ScrollViewer::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (!IsEnabled()) return;
        if ((GetKeyState(VK_CONTROL) & 0x8000) && ZoomMode() == Controls::ZoomMode::Enabled)
        {
            auto add = args.Key() == Key::Add || int(args.Key()) == VK_OEM_PLUS;
            auto subtract = args.Key() == Key::Subtract || int(args.Key()) == VK_OEM_MINUS;
            if (add || subtract)
            {
                args.Handled(zoom_at(ZoomFactor() * (add ? 1.1f : 1.f / 1.1f), ViewportWidth() / 2, ViewportHeight() / 2)
                    || !IsZoomChainingEnabled());
                return;
            }
        }
        double x = HorizontalOffset(), y = VerticalOffset();
        switch (args.Key())
        {
        case Key::Down: y += 16; break;
        case Key::Up: y -= 16; break;
        case Key::Right: x += 16; break;
        case Key::Left: x -= 16; break;
        case Key::PageUp: y -= ViewportHeight(); break;
        case Key::PageDown: y += ViewportHeight(); break;
        case Key::Home: y = 0; break;
        case Key::End: y = ScrollableHeight(); break;
        default: return;
        }
        if (x != HorizontalOffset() && HorizontalScrollMode() != ScrollMode::Disabled)
            args.Handled(ChangeView(snap(true, x), nullptr, nullptr, true));
        if (y != VerticalOffset() && VerticalScrollMode() != ScrollMode::Disabled)
            args.Handled(ChangeView(nullptr, snap(false, y), nullptr, true));
    }

    void ScrollViewer::OnBringIntoViewRequested(Xaml::BringIntoViewRequestedEventArgs const& args)
    {
        auto target = args.TargetElement();
        if (args.Handled() || !target || target == self()) return;
        Visual port = presenter.get();
        if (!port) port = self();
        auto ancestor = target;
        while (ancestor && ancestor != port)
        {
            if (ancestor.Visibility() == Xaml::Visibility::Collapsed) return;
            ancestor = node(ancestor).visual_parent();
        }
        if (!ancestor) return;

        // Transform to the viewport once. This already includes the current zoom
        // and scroll offsets, even when the target is in a nested scroll viewer.
        auto rect = target.TransformToVisual(port).TransformBounds(args.TargetRect());
        auto move = [](float& start, float& length, double page, double ratio, double current, double range,
            double& extra)
        {
            double delta{};
            if (!std::isnan(ratio)) delta = start + (length - page) * ratio;
            else
            {
                // For an oversized target, expose its nearest edge without
                // moving a target that already spans the entire viewport.
                auto end = double(start) + length - page;
                if (start < 0 && end < 0) delta = std::max(double(start), end);
                if (start > 0 && end > 0) delta = std::min(double(start), end);
            }
            auto aligned = std::clamp(current + delta, 0., range);
            auto destination = std::clamp(aligned - extra, 0., range);
            extra -= aligned - destination;
            start -= float(aligned - current);
            length = std::min(length, float(page));
            return destination;
        };
        auto dx = args.HorizontalOffset(), dy = args.VerticalOffset();
        double left = HorizontalOffset(), top = VerticalOffset();
        if (HorizontalScrollMode() != ScrollMode::Disabled && HorizontalScrollBarVisibility() != ScrollBarVisibility::Disabled)
            left = move(rect.X, rect.Width, ViewportWidth(), args.HorizontalAlignmentRatio(), left, ScrollableWidth(), dx);
        if (VerticalScrollMode() != ScrollMode::Disabled && VerticalScrollBarVisibility() != ScrollBarVisibility::Disabled)
            top = move(rect.Y, rect.Height, ViewportHeight(), args.VerticalAlignmentRatio(), top, ScrollableHeight(), dy);
        if (left != HorizontalOffset() || top != VerticalOffset())
            ChangeView(left, top, nullptr, !args.AnimationDesired());

        // The UIElement route continues to the outer scroller. Pass only the
        // residual offset so nested viewers do not apply the same shift twice.
        if (rect.X + rect.Width < 0 || rect.Y + rect.Height < 0 || rect.X > ViewportWidth() || rect.Y > ViewportHeight())
        {
            args.Handled(true);
            return;
        }
        if (port != self()) rect = port.TransformToVisual(self()).TransformBounds(rect);
        args.TargetElement(self());
        args.TargetRect(rect);
        args.HorizontalOffset(dx);
        args.VerticalOffset(dy);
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
        std::erase_if(anchors, [](auto& weak) { return !weak.get(); });
        auto candidates = single_threaded_vector<Visual>();
        for (auto& weak : anchors) if (auto child = weak.get()) candidates.Append(child);
        auto view = self().as<Controls::ScrollViewer>();
        auto content = Content().try_as<Visual>();
        auto args = make<AnchorRequestedEventArgs>(content, candidates);
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::ScrollViewer, Controls::AnchorRequestedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.ScrollViewer.AnchorRequested", view, args);
        if (auto anchor = args.Anchor()) return anchor;
        for (auto child : candidates)
        {
            if (!child || child.Visibility() == Xaml::Visibility::Collapsed) continue;
            auto ancestor = child;
            while (ancestor && ancestor != content) ancestor = node(ancestor).visual_parent();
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

#define WINUI_XAML_SCROLLVIEWER
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollContentPresenter/ScrollContentPresenter.cpp"
#undef WINUI_XAML_SCROLLVIEWER

    float ScrollViewer::DefaultZoomFactor() { return 1.f; }

    float ScrollViewer::DefaultMinZoomFactor() { return .1f; }

    float ScrollViewer::DefaultMaxZoomFactor() { return 10.f; }

    Controls::ScrollMode ScrollViewer::DefaultVerticalScrollMode() { return Controls::ScrollMode::Enabled; }

    Controls::ScrollMode ScrollViewer::DefaultHorizontalScrollMode() { return Controls::ScrollMode::Enabled; }

    Controls::ScrollBarVisibility ScrollViewer::DefaultVerticalScrollBarVisibility() { return Controls::ScrollBarVisibility::Visible; }

    Xaml::Visibility ScrollViewer::DefaultComputedVerticalScrollBarVisibility() { return Xaml::Visibility::Visible; }

    Xaml::Visibility ScrollViewer::DefaultComputedHorizontalScrollBarVisibility() { return Xaml::Visibility::Visible; }

    bool ScrollViewer::DefaultIsHorizontalRailEnabled() { return true; }

    bool ScrollViewer::DefaultIsVerticalRailEnabled() { return true; }

    bool ScrollViewer::DefaultIsHorizontalScrollChainingEnabled() { return true; }

    bool ScrollViewer::DefaultIsVerticalScrollChainingEnabled() { return true; }

    bool ScrollViewer::DefaultIsZoomChainingEnabled() { return true; }

    SnapPointsType ScrollViewer::DefaultHorizontalSnapPointsType() { return SnapPointsType::Optional; }

    SnapPointsType ScrollViewer::DefaultVerticalSnapPointsType() { return SnapPointsType::Optional; }

    SnapPointsType ScrollViewer::DefaultZoomSnapPointsType() { return SnapPointsType::Optional; }

    bool ScrollViewer::DefaultIsScrollInertiaEnabled() { return true; }

    bool ScrollViewer::DefaultIsZoomInertiaEnabled() { return true; }

    bool ScrollViewer::DefaultBringIntoViewOnFocusChange() { return true; }

    Controls::ZoomMode ScrollViewer::DefaultZoomMode() { return Controls::ZoomMode::Enabled; }

    void ScrollViewer::ScrollToHorizontalOffset(double x) { ChangeView(x, nullptr, nullptr, true); }

    void ScrollViewer::ScrollToVerticalOffset(double y) { ChangeView(nullptr, y, nullptr, true); }

    void ScrollViewer::ZoomToFactor(float scale) { ChangeView(nullptr, nullptr, scale, true); }

    void ScrollViewer::InvalidateScrollInfo() { InvalidateMeasure(); }
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
#define WINUI_XAML_SCROLLVIEWER
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/RangeBase/RangeBase.cpp"
#undef WINUI_XAML_SCROLLVIEWER
}

#endif
