// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ScrollViewer/ScrollViewer.mux.h"
#include "controls/ScrollViewerView/ScrollViewerView.mux.h"
#include "controls/ScrollViewerViewChangedEventArgs/ScrollViewerViewChangedEventArgs.mux.h"
#include "runtime/WinRT/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace UI::Composition::Interactions;
    using Position = winrt::Windows::Foundation::Numerics::float3;

    struct ScrollViewer::Interaction : implements<Interaction, IInteractionTrackerOwner>
    {
        explicit Interaction(weak_ref<ScrollViewer> const& value) : owner(value) {}

        void InteractingStateEntered(InteractionTracker const&, InteractionTrackerInteractingStateEnteredArgs const&)
        {
            auto view = owner.get();
            if (!view) return;
            if (view->timer) view->timer.Stop();
            view->timer = nullptr;
            prediction = nullptr;
            if (origin) return;
            origin = make<ScrollViewerView>(view->HorizontalOffset(), view->VerticalOffset(), view->ZoomFactor());
            view->raise<winrt::Windows::Foundation::EventHandler<ScrollViewer::Object>>(
                L"Microsoft.UI.Xaml.Controls.ScrollViewer.DirectManipulationStarted", view->self(), ScrollViewer::Object{ nullptr });
        }

        void InertiaStateEntered(InteractionTracker const&, InteractionTrackerInertiaStateEnteredArgs const& args)
        {
            if (auto view = owner.get(); view && origin)
            {
                auto position = args.ModifiedRestingPosition();
                auto scale = args.ModifiedRestingScale();
                prediction = destination(*view, position ? position.Value() : args.NaturalRestingPosition(),
                    scale ? scale.Value() : args.NaturalRestingScale(), true);
            }
        }

        void ValuesChanged(InteractionTracker const&, InteractionTrackerValuesChangedArgs const& args)
        {
            if (auto view = owner.get(); view && origin)
            {
                auto next = destination(*view, args.Position(), args.Scale(), false);
                if (next.HorizontalOffset() != view->HorizontalOffset() || next.VerticalOffset() != view->VerticalOffset() ||
                    next.ZoomFactor() != view->ZoomFactor())
                    view->apply(next, prediction ? prediction : next, true, bool(prediction));
            }
        }

        void IdleStateEntered(InteractionTracker const& tracker, InteractionTrackerIdleStateEnteredArgs const&)
        {
            auto view = owner.get();
            if (!view || !origin) return;
            auto next = destination(*view, tracker.Position(), tracker.Scale(), true);
            auto inertia = bool(prediction);
            prediction = nullptr;
            origin = nullptr;
            view->apply(next, next, false, inertia);
            view->sync_input();
            view->raise<winrt::Windows::Foundation::EventHandler<ScrollViewer::Object>>(
                L"Microsoft.UI.Xaml.Controls.ScrollViewer.DirectManipulationCompleted", view->self(), ScrollViewer::Object{ nullptr });
        }

        // Programmatic updates mirror the current view. Only direct input
        // starts a notification sequence, so neither callback ends one.
        void RequestIgnored(InteractionTracker const&, InteractionTrackerRequestIgnoredArgs const&) {}
        void CustomAnimationStateEntered(InteractionTracker const&, InteractionTrackerCustomAnimationStateEnteredArgs const&) {}

        void detach()
        {
            owner = {};
            origin = nullptr;
            prediction = nullptr;
        }

        View origin{ nullptr };

    private:
        weak_ref<ScrollViewer> owner;
        View prediction{ nullptr };

        View destination(ScrollViewer& view, Position position, float scale, bool settle)
        {
            scale = std::clamp(scale, view.MinZoomFactor(), view.MaxZoomFactor());
            auto target = settle ? view.snap_zoom(scale, origin.ZoomFactor()) : scale;
            auto adjust = [&](bool horizontal, double offset, double extent, double viewport, double start)
            {
                // Keep the viewport center fixed when a pinch lands on a zoom point.
                offset = (offset + viewport / 2) * (target / scale) - viewport / 2;
                if (settle && offset != start) offset = view.snap(horizontal, offset, start, target);
                return std::clamp(offset, 0., std::max(0., extent * target / view.ZoomFactor() - viewport));
            };
            return make<ScrollViewerView>(
                adjust(true, position.x, view.ExtentWidth(), view.ViewportWidth(), origin.HorizontalOffset()),
                adjust(false, position.y, view.ExtentHeight(), view.ViewportHeight(), origin.VerticalOffset()), target);
        }
    };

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

    void ScrollViewer::OnPointerPressed(Input::PointerRoutedEventArgs const& args)
    {
        if (!IsEnabled() || !Content() || args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Mouse) return;
        sync_input();
        if (!input) return;
        try { input.TryRedirectForManipulation(args.GetCurrentPoint(nullptr)); }
        catch (hresult_access_denied const&) { /* Another visual may already have taken the pointer. */ }
    }
}
