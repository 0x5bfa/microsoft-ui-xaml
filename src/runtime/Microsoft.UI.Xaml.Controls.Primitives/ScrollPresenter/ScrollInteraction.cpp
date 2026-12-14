// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollPresenterTestHooks/ScrollPresenterTestHooks.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollingScrollAnimationStartingEventArgs/ScrollingScrollAnimationStartingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollingScrollCompletedEventArgs/ScrollingScrollCompletedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollingZoomAnimationStartingEventArgs/ScrollingZoomAnimationStartingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollingZoomCompletedEventArgs/ScrollingZoomCompletedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollingScrollStartingEventArgs/ScrollingScrollStartingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollingZoomStartingEventArgs/ScrollingZoomStartingEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using Hooks = UI::Private::Controls::implementation::ScrollPresenterTestHooks;
    namespace interactions = UI::Composition::Interactions;
    using namespace interactions;
    using State = ScrollingInteractionState;
    using Float3 = winrt::Windows::Foundation::Numerics::float3;

    // InteractionTracker owns its callbacks. The visual tree owns the presenter.
    struct ScrollTrackerOwner : implements<ScrollTrackerOwner, IInteractionTrackerOwner>
    {
        explicit ScrollTrackerOwner(weak_ref<ScrollPresenter> const& value) : owner(value) {}
        void ValuesChanged(InteractionTracker const&, InteractionTrackerValuesChangedArgs const& args)
        {
            if (auto view = owner.get())
            {
                auto position = args.Position();
                view->apply(position.x, position.y, args.Scale());
                if (view->State() == State::Idle) view->finish(args.RequestId(), true);
            }
        }
        void RequestIgnored(InteractionTracker const&, InteractionTrackerRequestIgnoredArgs const& args)
        {
            if (auto view = owner.get()) view->finish(args.RequestId(), false, ScrollPresenter::Result::Ignored);
        }
        void InteractingStateEntered(InteractionTracker const&, InteractionTrackerInteractingStateEnteredArgs const&)
        {
            if (auto view = owner.get())
            {
                view->finish(INT32_MAX, true, ScrollPresenter::Result::Interrupted);
                view->transition(State::Interaction);
            }
        }
        void InertiaStateEntered(InteractionTracker const&, InteractionTrackerInertiaStateEnteredArgs const&)
        {
            if (auto view = owner.get()) view->transition(State::Inertia);
        }
        void IdleStateEntered(InteractionTracker const& tracker, InteractionTrackerIdleStateEnteredArgs const& args)
        {
            if (auto view = owner.get())
            {
                auto position = tracker.Position();
                view->apply(position.x, position.y, tracker.Scale());
                view->transition(State::Idle);
                view->finish(args.RequestId(), true);
            }
        }
        void CustomAnimationStateEntered(InteractionTracker const&, InteractionTrackerCustomAnimationStateEnteredArgs const&)
        {
            if (auto view = owner.get()) view->transition(State::Animation);
        }
    private:
        weak_ref<ScrollPresenter> owner;
    };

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

    static bool animated(ScrollingAnimationMode mode)
    {
        if (mode != ScrollingAnimationMode::Auto) return mode == ScrollingAnimationMode::Enabled;
        if (auto value = Hooks::IsAnimationsEnabledOverride()) return value.Value();
        BOOL enabled = TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
        return enabled != FALSE;
    }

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
}
