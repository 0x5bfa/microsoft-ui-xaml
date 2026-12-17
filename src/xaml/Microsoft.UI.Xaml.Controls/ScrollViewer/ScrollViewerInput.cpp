// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewerView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewerViewChangedEventArgs.h"
#include "xaml/hosting/Host.h"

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

#define WINUI_XAML_FROM_SCROLLVIEWERINPUT
#include "xaml/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewer.cpp"
#undef WINUI_XAML_FROM_SCROLLVIEWERINPUT

}
