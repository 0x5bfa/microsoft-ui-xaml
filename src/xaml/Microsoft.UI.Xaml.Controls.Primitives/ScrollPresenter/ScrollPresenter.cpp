// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_SCROLLCONTROLLERS)
    void ScrollPresenter::attach(Axis& axis, Controller const& controller, bool across)
    {
        auto old = axis.controller.get();
        if (old == controller) return;
        axis.to.revoke();
        axis.by.revoke();
        axis.velocity.revoke();
        axis.changed.revoke();
        axis.pan.revoke();
        if (old)
            if (auto info = old.PanningInfo())
                info.SetPanningElementExpressionAnimationSources(nullptr, L"", L"", L"", L"");
        axis.controller.set(controller);
        if (controller)
        {
            auto weak = get_weak();
            axis.to = controller.ScrollToRequested(auto_revoke,
                [weak, across](Controller const& sender, Primitives::ScrollControllerScrollToRequestedEventArgs const& args)
            {
                if (auto view = weak.get())
                    args.CorrelationId(view->scroll(across ? args.Offset() : view->x, across ? view->y : args.Offset(),
                        args.Options(), sender, view->next_id()));
            });
            axis.by = controller.ScrollByRequested(auto_revoke,
                [weak, across](Controller const& sender, Primitives::ScrollControllerScrollByRequestedEventArgs const& args)
            {
                if (auto view = weak.get())
                    args.CorrelationId(view->scroll(view->x + (across ? args.OffsetDelta() : 0),
                        view->y + (across ? 0 : args.OffsetDelta()), args.Options(), sender, view->next_id()));
            });
            axis.velocity = controller.AddScrollVelocityRequested(auto_revoke,
                [weak, across](Controller const& sender, Primitives::ScrollControllerAddScrollVelocityRequestedEventArgs const& args)
            {
                if (auto view = weak.get())
                {
                    auto speed = args.OffsetVelocity();
                    Center rate{ nullptr };
                    if (auto decay = args.InertiaDecayRate())
                        rate = Point{ across ? decay.Value() : .95f, across ? .95f : decay.Value() };
                    args.CorrelationId(view->velocity({ across ? speed : 0.f, across ? 0.f : speed }, rate, sender));
                }
            });
            if (auto info = controller.PanningInfo())
            {
                axis.changed = info.Changed(auto_revoke, [weak, across](auto&&, auto&&)
                {
                    if (auto view = weak.get()) view->panning(across ? view->horizontal : view->vertical, across);
                });
                axis.pan = info.PanRequested(auto_revoke,
                    [weak, across](auto&&, Primitives::ScrollControllerPanRequestedEventArgs const& args)
                {
                    if (auto view = weak.get())
                    {
                        auto source = across ? view->horizontal.input : view->vertical.input;
                        if (!source) return;
                        try
                        {
                            source.TryRedirectForManipulation(args.PointerPoint());
                            args.Handled(true);
                        }
                        catch (hresult_access_denied const&) {}
                    }
                });
            }
        }
        panning(axis, across);
        sync_controls();
    }

    void ScrollPresenter::panning(Axis& axis, bool across)
    {
        using namespace UI::Composition::Interactions;
        auto& other = across ? vertical : horizontal;
        if (axis.input && axis.input != other.input)
        {
            tracker.InteractionSources().Remove(axis.input);
            Hooks::sources(presenter());
        }
        axis.input = nullptr;
        axis.sources = nullptr;
        auto controller = axis.controller.get();
        auto info = controller ? controller.PanningInfo() : nullptr;
        if (!info || !info.PanningElementAncestor()) return;
        ensure_tracker();
        auto visual = node(info.PanningElementAncestor()).GetVisualInternal();
        auto compositor = visual.Compositor();
        if (other.input && other.input.Source() == visual) axis.input = other.input;
        else
        {
            axis.input = InputSource::Create(visual);
            tracker.InteractionSources().Add(axis.input);
            Hooks::sources(presenter());
        }
        auto panX = info.PanOrientation() == Controls::Orientation::Horizontal;
        if (panX)
        {
            axis.input.IsPositionXRailsEnabled(info.IsRailEnabled());
            axis.input.PositionXSourceMode(InteractionSourceMode::EnabledWithoutInertia);
        }
        else
        {
            axis.input.IsPositionYRailsEnabled(info.IsRailEnabled());
            axis.input.PositionYSourceMode(InteractionSourceMode::EnabledWithoutInertia);
        }
        axis.sources = compositor.CreatePropertySet();
        axis.sources.InsertScalar(L"MinOffset", 0);
        axis.sources.InsertScalar(L"Multiplier", 1);
        sync_controls();
        info.SetPanningElementExpressionAnimationSources(axis.sources, L"MinOffset", L"MaxOffset", L"Offset", L"Multiplier");

        // A controller's pan orientation is independent of the dimension it drives.
        auto rule = CompositionConditionalValue::Create(compositor);
        rule.Condition(compositor.CreateExpressionAnimation(L"true"));
        hstring component = across ? L".X" : L".Y";
        auto movement = compositor.CreateExpressionAnimation(
            hstring(L"Clamp(data.Multiplier * source.DeltaPosition") + (panX ? L".X" : L".Y") +
            L", it.Position" + component + L" - it.MaxPosition" + component +
            L", it.Position" + component + L" - it.MinPosition" + component + L")");
        movement.SetReferenceParameter(L"data", axis.sources);
        movement.SetReferenceParameter(L"source", axis.input);
        movement.SetReferenceParameter(L"it", tracker);
        rule.Value(movement);
        auto rules = single_threaded_vector<CompositionConditionalValue>();
        rules.Append(rule);
        if (across) axis.input.ConfigureDeltaPositionXModifiers(rules);
        else axis.input.ConfigureDeltaPositionYModifiers(rules);
    }

    void ScrollPresenter::sync_controls()
    {
        auto sync = [](Axis& axis, ScrollingScrollMode mode, double range, double position, double page)
        {
            if (range < .0001) range = 0;
            if (axis.sources)
            {
                axis.sources.InsertScalar(L"MaxOffset", float(range));
                axis.sources.InsertScalar(L"Offset", float(std::min(range, position)));
            }
            if (auto controller = axis.controller.get())
            {
                controller.SetIsScrollable(mode == ScrollingScrollMode::Enabled);
                controller.SetValues(0, range, std::min(range, position), page);
            }
        };
        sync(horizontal, ComputedHorizontalScrollMode(), ScrollableWidth(), x, ViewportWidth());
        sync(vertical, ComputedVerticalScrollMode(), ScrollableHeight(), y, ViewportHeight());
    }

    void ScrollPresenter::class_PointerWheelChanged(Input::PointerRoutedEventArgs const& args)
    {
        if ((IgnoredInputKinds() & ScrollingInputKinds::MouseWheel) != ScrollingInputKinds::None || !Content()) return;
        using Keys = mux::runtime::Modifiers;
        auto point = args.GetCurrentPoint(self());
        auto delta = point.Properties().MouseWheelDelta() / 120.;
        if ((args.KeyModifiers() & Keys::Control) != Keys::None && ZoomMode() == ScrollingZoomMode::Enabled)
        {
            auto p = point.Position();
            auto factor = float(zoom * std::pow(1.1, delta));
            if ((factor > zoom && zoom < MaxZoomFactor()) || (factor < zoom && zoom > MinZoomFactor()))
            {
                ZoomTo(factor, Point{ p.X, p.Y }, ScrollingZoomOptions(ScrollingAnimationMode::Disabled));
                args.Handled(ZoomChainMode() != ScrollingChainMode::Always);
            }
            else args.Handled(ZoomChainMode() == ScrollingChainMode::Never);
            return;
        }
        bool across = point.Properties().IsHorizontalMouseWheel();
        double distance = 48 * (across ? delta : -delta);
        across |= (args.KeyModifiers() & Keys::Shift) != Keys::None || !ScrollableHeight();
        auto mode = across ? ComputedHorizontalScrollMode() : ComputedVerticalScrollMode();
        auto chain = across ? HorizontalScrollChainMode() : VerticalScrollChainMode();
        auto position = across ? x : y;
        auto limit = across ? ScrollableWidth() : ScrollableHeight();
        if (mode == ScrollingScrollMode::Enabled && std::clamp(position + distance, 0., limit) != position)
        {
            ScrollBy(across ? distance : 0, across ? 0 : distance, ScrollingScrollOptions(ScrollingAnimationMode::Disabled));
            args.Handled(chain != ScrollingChainMode::Always);
        }
        else args.Handled(chain == ScrollingChainMode::Never);
    }

    void ScrollPresenter::class_KeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using Key = mux::runtime::Key;
        auto key = args.Key();
        auto kind = key >= Key::GamepadA && key <= Key::GamepadRightThumbstickLeft ?
            ScrollingInputKinds::Gamepad : ScrollingInputKinds::Keyboard;
        if ((IgnoredInputKinds() & kind) != ScrollingInputKinds::None) return;
        auto left = x, top = y;
        switch (key)
        {
        case Key::Up: case Key::GamepadDPadUp: top -= ViewportHeight() * .15; break;
        case Key::Down: case Key::GamepadDPadDown: top += ViewportHeight() * .15; break;
        case Key::Left: case Key::GamepadDPadLeft: left -= ViewportWidth() * .15; break;
        case Key::Right: case Key::GamepadDPadRight: left += ViewportWidth() * .15; break;
        case Key::PageUp: case Key::GamepadLeftTrigger: top -= ViewportHeight(); break;
        case Key::PageDown: case Key::GamepadRightTrigger: top += ViewportHeight(); break;
        case Key::Home: if (ScrollableHeight()) top = 0; else left = 0; break;
        case Key::End: if (ScrollableHeight()) top = ScrollableHeight(); else left = ScrollableWidth(); break;
        default: return;
        }
        left = ComputedHorizontalScrollMode() == ScrollingScrollMode::Enabled ? std::clamp(left, 0., ScrollableWidth()) : x;
        top = ComputedVerticalScrollMode() == ScrollingScrollMode::Enabled ? std::clamp(top, 0., ScrollableHeight()) : y;
        if (left != x || top != y) args.Handled(ScrollTo(left, top) != -1);
    }
#elif defined(WINUI_XAML_FROM_SCROLLINTERACTION_1)
    void ScrollPresenter::transition(Interaction next)
    {
        if (state == next) return;
        state = next;
        emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.StateChanged", Object{ nullptr });
    }

    void ScrollPresenter::finish(int32_t request, bool through, Result result)
    {
        std::vector<std::pair<Request, Result>> completed;
        for (auto it = requests.begin(); it != requests.end() && it->first <= request;)
        {
            if (through || request == it->first)
            {
                completed.emplace_back(it->second, request == it->first ? result : Result::Interrupted);
                it = requests.erase(it);
            }
            else ++it;
        }
        for (auto const& [item, status] : completed)
        {
            if (auto controller = item.source.get()) controller.NotifyRequestedScrollCompleted(item.id);
            else if (item.scale)
                emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.ZoomCompleted",
                    make<Controls::implementation::ScrollingZoomCompletedEventArgs>(item.id, status));
            else
                emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.ScrollCompleted",
                    make<Controls::implementation::ScrollingScrollCompletedEventArgs>(item.id, status));
        }
    }

    void ScrollPresenter::ensure_tracker()
    {
        if (tracker) return;
        auto visual = GetVisualInternal();
        tracker = Tracker::CreateWithOwner(visual.Compositor(), make<ScrollTrackerOwner>(get_weak()));
        input = InputSource::Create(visual);
        tracker.InteractionSources().Add(input);
        Hooks::sources(presenter());
        start_expression(1);
        start_expression(2);
        start_expression(0);
        sync_tracker();
        if (zoom != 1) tracker.TryUpdateScale(zoom, {});
        if (x || y) tracker.TryUpdatePosition({ float(x), float(y), 0 });
    }

    void ScrollPresenter::start_expression(int index)
    {
        if (!index && !Content()) return;
        hstring property = index == 0 ? L"Offset" : index == 1 ? L"MinPosition" : L"MaxPosition";
        UI::Composition::CompositionObject target = tracker;
        if (!index) target = node(Content()).GetVisualInternal();
        target.StopAnimation(property);
        if (expressions[index].empty())
        {
            Hooks::expression(presenter(), false, property);
            return;
        }
        if (index)
        {
            auto point = limits[index - 1];
            if (!std::isnan(point.x) || !std::isnan(point.y))
            {
                auto value = index == 1 ? Hooks::GetMinPosition(presenter()) : Hooks::GetMaxPosition(presenter());
                if (index == 1) tracker.MinPosition({ value.x, value.y, 0 });
                else tracker.MaxPosition({ value.x, value.y, 0 });
                Hooks::expression(presenter(), false, property);
                return;
            }
        }
        auto expression = tracker.Compositor().CreateExpressionAnimation(expressions[index]);
        expression.SetReferenceParameter(L"data", ExpressionAnimationSources());
        expression.SetReferenceParameter(L"it", tracker);
        expression.SetVector2Parameter(L"adjustment", Hooks::GetArrangeRenderSizesDelta(presenter()));
        target.StartAnimation(property, expression);
        Hooks::expression(presenter(), true, property);
    }

    void ScrollPresenter::sync_tracker()
    {
        auto minimum = std::max(0.f, float(MinZoomFactor()));
        auto maximum = std::max(minimum, float(MaxZoomFactor()));
        if (minimum > tracker.MaxScale()) tracker.MaxScale(maximum);
        if (minimum != tracker.MinScale()) tracker.MinScale(minimum);
        if (maximum != tracker.MaxScale()) tracker.MaxScale(maximum);
        input.IsPositionXRailsEnabled(HorizontalScrollRailMode() == ScrollingRailMode::Enabled);
        input.IsPositionYRailsEnabled(VerticalScrollRailMode() == ScrollingRailMode::Enabled);
        input.PositionXChainingMode(InteractionChainingMode(HorizontalScrollChainMode()));
        input.PositionYChainingMode(InteractionChainingMode(VerticalScrollChainMode()));
        input.ScaleChainingMode(InteractionChainingMode(ZoomChainMode()));
        using Mode = InteractionSourceMode;
        input.PositionXSourceMode(ComputedHorizontalScrollMode() == ScrollingScrollMode::Enabled ?
            Mode::EnabledWithInertia : Mode::Disabled);
        input.PositionYSourceMode(ComputedVerticalScrollMode() == ScrollingScrollMode::Enabled ?
            Mode::EnabledWithInertia : Mode::Disabled);
        input.ScaleSourceMode(ZoomMode() == ScrollingZoomMode::Enabled ? Mode::EnabledWithInertia : Mode::Disabled);
        input.ManipulationRedirectionMode(VisualInteractionSourceRedirectionMode::CapableTouchpadOnly);
        if (snapDirty) configure_snap_points();
    }
#elif defined(WINUI_XAML_FROM_SCROLLINTERACTION_2)
    int32_t ScrollPresenter::ScrollTo(double left, double top, ScrollingScrollOptions const& options)
    {
        mux::runtime::trace_control(*this, L"ScrollPresenter", L"ScrollTo");
        return scroll(left, top, options, nullptr, next_id());
    }

    int32_t ScrollPresenter::ScrollBy(double dx, double dy, ScrollingScrollOptions const& options)
    {
        mux::runtime::trace_control(*this, L"ScrollPresenter", L"ScrollBy");
        return ScrollTo(x + dx, y + dy, options);
    }

    int32_t ScrollPresenter::scroll(double left, double top, ScrollingScrollOptions const& options,
        Controller const& controller, int32_t id)
    {
        if (!std::isfinite(left) || !std::isfinite(top)) throw hresult_invalid_argument();
        if (!Content()) return -1;
        if (!ready)
        {
            deferred.emplace_back([this, left, top, options, source = weak_ref<Controller>(controller), id]
                { scroll(left, top, options, source.get(), id); });
            return id;
        }
        ensure_tracker();
        if (!options || options.SnapPointsMode() == ScrollingSnapPointsMode::Default)
        {
            left = snapped(left, 0);
            top = snapped(top, 1);
        }
        left = std::clamp(left, 0., ScrollableWidth());
        top = std::clamp(top, 0., ScrollableHeight());
        Point from{ float(x), float(y) }, to{ float(left), float(top) };
        int32_t request;
        if (animated(options ? options.AnimationMode() : ScrollingAnimationMode::Auto) && from != to)
        {
            auto animation = tracker.Compositor().CreateVector3KeyFrameAnimation();
            animation.InsertKeyFrame(1, Float3{ to.x, to.y, 0 });
            animation.Duration(Hooks::offsets.duration(std::hypot(left - x, top - y)));
            UI::Composition::CompositionAnimation custom{ nullptr };
            if (controller) custom = controller.GetScrollAnimation(id, from, to, animation);
            else
            {
                auto args = make<Controls::implementation::ScrollingScrollAnimationStartingEventArgs>(id, animation, from, to);
                emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.ScrollAnimationStarting", args);
                custom = args.Animation();
            }
            request = tracker.TryUpdatePositionWithAnimation(custom ? custom : animation);
        }
        else
        {
            request = tracker.TryUpdatePosition({ to.x, to.y, 0 });
            emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.ScrollStarting",
                make<Controls::implementation::ScrollingScrollStartingEventArgs>(id, left, top, zoom));
        }
        remember(request, { id, false, weak_ref<Controller>(controller) }, from == to);
        return id;
    }

    void ScrollPresenter::remember(int32_t request, Request const& operation, bool unchanged)
    {
        requests.insert_or_assign(request, operation);
        // A no-op position change can produce neither a ValuesChanged nor an Idle callback.
        if (unchanged || !request)
        {
            auto complete = [weak = get_weak(), request] { if (auto view = weak.get()) view->finish(request, false); };
            if (!DispatcherQueue() || !DispatcherQueue().TryEnqueue(complete)) complete();
        }
    }

    int32_t ScrollPresenter::AddScrollVelocity(Point const& speed, Center const& decay)
    {
        mux::runtime::trace_control(*this, L"ScrollPresenter", L"AddScrollVelocity");
        return velocity(speed, decay, nullptr);
    }

    int32_t ScrollPresenter::velocity(Point const& speed, Center const& decay, Controller const& source)
    {
        if (!Content()) return -1;
        ensure_tracker();
        if (decay)
        {
            auto rate = decay.Value();
            tracker.PositionInertiaDecayRate(Float3{ std::clamp(rate.x, 0.f, 1.f), std::clamp(rate.y, 0.f, 1.f), 0 });
        }
        else tracker.PositionInertiaDecayRate(nullptr);
        auto id = next_id();
        auto request = tracker.TryUpdatePositionWithAdditionalVelocity({ speed.x, speed.y, 0 });
        remember(request, { id, false, weak_ref<Controller>(source) }, speed == Point{});
        return id;
    }

    ScrollPresenter::Point ScrollPresenter::center(Center const& value)
    {
        return value ? value.Value() : Point{ viewport.Width / 2, viewport.Height / 2 };
    }

    int32_t ScrollPresenter::ZoomTo(float factor, Center const& pivot, ScrollingZoomOptions const& options)
    {
        mux::runtime::trace_control(*this, L"ScrollPresenter", L"ZoomTo");
        if (!Content()) return -1;
        if (!std::isfinite(factor)) throw hresult_invalid_argument();
        return zoom_to(factor, pivot, options, next_id());
    }

    int32_t ScrollPresenter::zoom_to(float factor, Center const& pivot, ScrollingZoomOptions const& options, int32_t id)
    {
        if (!ready)
        {
            deferred.emplace_back([this, factor, pivot, options, id] { zoom_to(factor, pivot, options, id); });
            return id;
        }
        ensure_tracker();
        if (!options || options.SnapPointsMode() == ScrollingSnapPointsMode::Default)
            factor = float(snapped(factor, 2));
        factor = std::clamp(factor, tracker.MinScale(), tracker.MaxScale());
        auto p = center(pivot);
        Float3 origin{ p.x, p.y, 0 };
        int32_t request;
        if (animated(options ? options.AnimationMode() : ScrollingAnimationMode::Auto) && factor != zoom)
        {
            auto animation = tracker.Compositor().CreateScalarKeyFrameAnimation();
            animation.InsertKeyFrame(1, factor);
            animation.Duration(Hooks::zoom.duration(std::abs(factor - zoom)));
            auto args = make<Controls::implementation::ScrollingZoomAnimationStartingEventArgs>(id, animation, p, zoom, factor);
            emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.ZoomAnimationStarting", args);
            request = tracker.TryUpdateScaleWithAnimation(args.Animation(), origin);
        }
        else
        {
            request = tracker.TryUpdateScale(factor, origin);
            auto ratio = zoom > 0 ? factor / zoom : 1.f;
            auto left = std::clamp((x + p.x) * ratio - p.x, 0., std::max(0., ExtentWidth() * factor - ViewportWidth()));
            auto top = std::clamp((y + p.y) * ratio - p.y, 0., std::max(0., ExtentHeight() * factor - ViewportHeight()));
            emit(L"Microsoft.UI.Xaml.Controls.Primitives.ScrollPresenter.ZoomStarting",
                make<Controls::implementation::ScrollingZoomStartingEventArgs>(id, left, top, factor));
        }
        remember(request, { id, true, {} }, factor == zoom);
        return id;
    }

    int32_t ScrollPresenter::ZoomBy(float delta, Center const& pivot, ScrollingZoomOptions const& options)
    {
        mux::runtime::trace_control(*this, L"ScrollPresenter", L"ZoomBy");
        return ZoomTo(zoom + delta, pivot, options);
    }

    int32_t ScrollPresenter::AddZoomVelocity(float speed, Center const& pivot, Decay const& decay)
    {
        mux::runtime::trace_control(*this, L"ScrollPresenter", L"AddZoomVelocity");
        if (!Content()) return -1;
        ensure_tracker();
        if (decay) tracker.ScaleInertiaDecayRate(std::clamp(decay.Value(), 0.f, 1.f));
        else tracker.ScaleInertiaDecayRate(nullptr);
        auto id = next_id();
        auto p = center(pivot);
        auto request = tracker.TryUpdateScaleWithAdditionalVelocity(speed, { p.x, p.y, 0 });
        remember(request, { id, true, {} }, speed == 0);
        return id;
    }
#elif defined(WINUI_XAML_FROM_SCROLLSNAPPOINTS)
    double ScrollPresenter::snapped(double offset, int dimension)
    {
        auto scale = dimension == 2 ? 1. : double(zoom);
        if (!scale) return offset;
        auto target = offset / scale;
        for (auto const& point : consolidate(*this, dimension))
        {
            if (target < point.low || target > point.high) continue;
            auto value = point.first;
            if (point.interval)
                value = std::clamp(value + std::floor((target - value) / point.interval + .5) * point.interval,
                    point.first, point.last);
            return value * scale;
        }
        return offset;
    }

    void ScrollPresenter::configure_snap_points()
    {
        using namespace UI::Composition::Interactions;
        auto compositor = tracker.Compositor();
        auto modifiers = [&](int dimension)
        {
            auto result = single_threaded_vector<InteractionTrackerInertiaModifier>();
            hstring natural = dimension == 2 ? L"T.NaturalRestingScale" :
                dimension ? L"(T.NaturalRestingPosition.Y / T.Scale)" : L"(T.NaturalRestingPosition.X / T.Scale)";
            for (auto const& point : consolidate(*this, dimension))
            {
                auto modifier = InteractionTrackerInertiaRestingValue::Create(compositor);
                auto condition = compositor.CreateExpressionAnimation(natural + L" >= lo && " + natural + L" <= hi");
                condition.SetReferenceParameter(L"T", tracker);
                condition.SetScalarParameter(L"lo", std::isfinite(point.low) ? float(point.low) : -FLT_MAX);
                condition.SetScalarParameter(L"hi", std::isfinite(point.high) ? float(point.high) : FLT_MAX);
                modifier.Condition(condition);
                hstring expression = L"firstPoint";
                if (point.interval)
                    expression = L"Clamp(firstPoint + Floor((" + natural +
                        L" - firstPoint) / stepSize + 0.5) * stepSize, firstPoint, lastPoint)";
                if (dimension != 2) expression = expression + L" * T.Scale";
                auto value = compositor.CreateExpressionAnimation(expression);
                value.SetScalarParameter(L"firstPoint", float(point.first));
                if (dimension != 2 || point.interval) value.SetReferenceParameter(L"T", tracker);
                if (point.interval)
                {
                    value.SetScalarParameter(L"stepSize", float(point.interval));
                    value.SetScalarParameter(L"lastPoint", float(point.last));
                }
                modifier.RestingValue(value);
                result.Append(modifier);
            }
            return result;
        };
        tracker.ConfigurePositionXInertiaModifiers(modifiers(0));
        tracker.ConfigurePositionYInertiaModifiers(modifiers(1));
        tracker.ConfigureScaleInertiaModifiers(modifiers(2));
        snapDirty = false;
    }
#else
#include "xaml/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "xaml/Microsoft.UI.Private.Controls/ScrollPresenterTestHooks/ScrollPresenterTestHooks.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollingAnchorRequestedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollingBringingIntoViewEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollingScrollCompletedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ScrollPresenterAutomationPeer/ScrollPresenterAutomationPeer.h"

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

    ScrollingContentOrientation ScrollPresenter::DefaultContentOrientation() { return ScrollingContentOrientation::Both; }

    ScrollingChainMode ScrollPresenter::DefaultHorizontalScrollChainMode() { return ScrollingChainMode::Auto; }

    ScrollingChainMode ScrollPresenter::DefaultVerticalScrollChainMode() { return ScrollingChainMode::Auto; }

    ScrollingRailMode ScrollPresenter::DefaultHorizontalScrollRailMode() { return ScrollingRailMode::Enabled; }

    ScrollingRailMode ScrollPresenter::DefaultVerticalScrollRailMode() { return ScrollingRailMode::Enabled; }

    ScrollingChainMode ScrollPresenter::DefaultZoomChainMode() { return ScrollingChainMode::Auto; }

    ScrollingInputKinds ScrollPresenter::DefaultIgnoredInputKinds() { return ScrollingInputKinds::None; }

    double ScrollPresenter::DefaultHorizontalAnchorRatio() { return 0.; }

    double ScrollPresenter::DefaultVerticalAnchorRatio() { return 0.; }

    bool ScrollPresenter::DefaultCanContentRenderOutsideBounds() { return false; }

    ScrollingScrollMode ScrollPresenter::DefaultHorizontalScrollMode() { return ScrollingScrollMode::Auto; }

    ScrollingScrollMode ScrollPresenter::DefaultVerticalScrollMode() { return ScrollingScrollMode::Auto; }

    ScrollingScrollMode ScrollPresenter::DefaultComputedHorizontalScrollMode() { return ScrollingScrollMode::Disabled; }

    ScrollingScrollMode ScrollPresenter::DefaultComputedVerticalScrollMode() { return ScrollingScrollMode::Disabled; }

    ScrollingZoomMode ScrollPresenter::DefaultZoomMode() { return ScrollingZoomMode::Disabled; }

    double ScrollPresenter::DefaultMinZoomFactor() { return .1; }

    double ScrollPresenter::DefaultMaxZoomFactor() { return 10.; }

    void ScrollPresenter::ValidateZoomFactoryBoundary(double value)
    {
        if (!std::isfinite(value)) throw hresult_invalid_argument(L"Zoom-factor boundary must be finite.");
    }

    void ScrollPresenter::ValidateAnchorRatio(double value)
    {
        if (value < 0 || value > 1) throw hresult_invalid_argument(L"Anchor ratio must be NaN or between 0 and 1.");
    }

    double ScrollPresenter::HorizontalOffset() { return x; }

    double ScrollPresenter::VerticalOffset() { return y; }

    float ScrollPresenter::ZoomFactor() { return zoom; }

    double ScrollPresenter::ExtentWidth() { return extent.Width; }

    double ScrollPresenter::ExtentHeight() { return extent.Height; }

    double ScrollPresenter::ViewportWidth() { return viewport.Width; }

    double ScrollPresenter::ViewportHeight() { return viewport.Height; }

    double ScrollPresenter::ScrollableWidth() { return std::max(0., ExtentWidth() * zoom - ViewportWidth()); }

    double ScrollPresenter::ScrollableHeight() { return std::max(0., ExtentHeight() * zoom - ViewportHeight()); }

    ScrollPresenter::Interaction ScrollPresenter::State() { return state; }

    ScrollPresenter::ScrollPoints ScrollPresenter::HorizontalSnapPoints() { return horizontalPoints; }

    ScrollPresenter::ScrollPoints ScrollPresenter::VerticalSnapPoints() { return verticalPoints; }

    ScrollPresenter::ZoomPoints ScrollPresenter::ZoomSnapPoints() { return zoomPoints; }

    ScrollPresenter::Controller ScrollPresenter::HorizontalScrollController() { return horizontal.controller.get(); }

    ScrollPresenter::Controller ScrollPresenter::VerticalScrollController() { return vertical.controller.get(); }

    void ScrollPresenter::HorizontalScrollController(Controller const& value) { attach(horizontal, value, true); }

    void ScrollPresenter::VerticalScrollController(Controller const& value) { attach(vertical, value, false); }

    ScrollPresenter::Presenter ScrollPresenter::presenter() { return self().as<Presenter>(); }

    int32_t ScrollPresenter::next_id() { return correlation = correlation == INT32_MAX ? 0 : correlation + 1; }
}
#endif
