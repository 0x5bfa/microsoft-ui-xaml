// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/ManipulationGesture.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ScrollPresenter/ScrollPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollViewer/ScrollViewer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ScrollViewerView/ScrollViewerView.mux.h"

namespace mux::runtime
{
    using namespace winrt;
    namespace controls = xaml::Controls;
    using Viewer = controls::implementation::ScrollViewer;
    using View = controls::implementation::ScrollViewerView;
    using Presenter = controls::Primitives::implementation::ScrollPresenter;
    using State = controls::ScrollingInteractionState;
    using Mode = ManipulationMode;
    using Device = input::PointerDeviceType;
    using Notification = winrt::Windows::Foundation::EventHandler<Object>;

    Mode DirectManipulation::modes(Visual const& element, Device device)
    {
        if (device != Device::Touch && device != Device::Pen) return Mode::None;
        auto result = Mode::None;
        if (auto view = element.try_as<controls::ScrollViewer>())
        {
            if (!view.Content() || !view.IsEnabled()) return result;
            auto zoom = view.ZoomMode() == controls::ZoomMode::Enabled;
            if (view.HorizontalScrollMode() != controls::ScrollMode::Disabled &&
                view.HorizontalScrollBarVisibility() != controls::ScrollBarVisibility::Disabled &&
                (view.ScrollableWidth() > 0 || zoom || !view.IsHorizontalScrollChainingEnabled()))
                result |= view.IsHorizontalRailEnabled() ? Mode::TranslateRailsX : Mode::TranslateX;
            if (view.VerticalScrollMode() != controls::ScrollMode::Disabled &&
                view.VerticalScrollBarVisibility() != controls::ScrollBarVisibility::Disabled &&
                (view.ScrollableHeight() > 0 || zoom || !view.IsVerticalScrollChainingEnabled()))
                result |= view.IsVerticalRailEnabled() ? Mode::TranslateRailsY : Mode::TranslateY;
            if (result != Mode::None && view.IsScrollInertiaEnabled()) result |= Mode::TranslateInertia;
            if (zoom)
            {
                result |= Mode::Scale;
                if (view.IsZoomInertiaEnabled()) result |= Mode::ScaleInertia;
            }
        }
        else if (auto part = element.try_as<controls::Primitives::ScrollPresenter>())
        {
            using Kinds = controls::ScrollingInputKinds;
            auto kind = device == Device::Touch ? Kinds::Touch : Kinds::Pen;
            if (!part.Content() || (part.IgnoredInputKinds() & kind) != Kinds::None) return result;
            if (part.ComputedHorizontalScrollMode() == controls::ScrollingScrollMode::Enabled)
                result |= part.HorizontalScrollRailMode() == controls::ScrollingRailMode::Enabled ?
                    Mode::TranslateRailsX : Mode::TranslateX;
            if (part.ComputedVerticalScrollMode() == controls::ScrollingScrollMode::Enabled)
                result |= part.VerticalScrollRailMode() == controls::ScrollingRailMode::Enabled ?
                    Mode::TranslateRailsY : Mode::TranslateY;
            if (result != Mode::None) result |= Mode::TranslateInertia;
            if (part.ZoomMode() == controls::ScrollingZoomMode::Enabled) result |= Mode::Scale | Mode::ScaleInertia;
        }
        return result;
    }

    bool DirectManipulation::redirect(Visual const& element, input::PointerPoint const& point)
    {
        try
        {
            if (auto view = element.try_as<controls::ScrollViewer>())
            {
                auto impl = get_self<Viewer>(view);
                impl->sync_input();
                if (!impl->input) return false;
                impl->input.TryRedirectForManipulation(point);
            }
            else
            {
                auto impl = get_self<Presenter>(element.as<controls::Primitives::ScrollPresenter>());
                impl->ensure_tracker();
                impl->input.TryRedirectForManipulation(point);
            }
            return true;
        }
        catch (hresult_access_denied const&) { return false; }
    }

    bool DirectManipulation::cancel(Visual const& element, bool pending)
    {
        if (auto view = element.try_as<controls::ScrollViewer>())
        {
            auto impl = get_self<Viewer>(view);
            bool active = impl->manipulating();
            if (!active && !pending) return false;
            impl->release_input();
            if (active)
            {
                auto value = make<View>(view.HorizontalOffset(), view.VerticalOffset(), view.ZoomFactor());
                impl->apply(value, value, false, false);
                impl->raise<Notification>(L"Microsoft.UI.Xaml.Controls.ScrollViewer.DirectManipulationCompleted",
                    view, Object{ nullptr });
            }
            return true;
        }
        if (auto part = element.try_as<controls::Primitives::ScrollPresenter>())
        {
            auto impl = get_self<Presenter>(part);
            if (!pending && impl->state != State::Interaction && impl->state != State::Inertia) return false;
            if (impl->tracker)
            {
                // Release contacts without taking down the independent controller sources.
                auto sources = impl->tracker.InteractionSources();
                sources.Remove(impl->input);
                sources.Add(impl->input);
                impl->tracker.TryUpdatePosition({ float(impl->x), float(impl->y), 0 });
            }
            impl->transition(State::Idle);
            impl->finish(INT32_MAX, true, Presenter::Result::Interrupted);
            return true;
        }
        return false;
    }

    void DirectManipulation::begin(Visual const& element)
    {
        if (auto view = element.try_as<controls::ScrollViewer>())
        {
            auto impl = get_self<Viewer>(view);
            if (impl->timer) impl->timer.Stop();
            impl->timer = nullptr;
            impl->directOrigin = make<View>(view.HorizontalOffset(), view.VerticalOffset(), view.ZoomFactor());
            impl->raise<Notification>(L"Microsoft.UI.Xaml.Controls.ScrollViewer.DirectManipulationStarted", view, Object{ nullptr });
        }
        else
        {
            auto impl = get_self<Presenter>(element.as<controls::Primitives::ScrollPresenter>());
            impl->finish(INT32_MAX, true, Presenter::Result::Interrupted);
            impl->transition(State::Interaction);
        }
    }

    void DirectManipulation::update(Visual const& element, Motion const& motion, bool final)
    {
        auto position = motion.position;
        auto delta = motion.delta;
        if (final) delta = { {}, 1 };
        // Transform the content about the contact centroid before translating.
        auto transform = [](double offset, float point, float distance, float factor)
        {
            return (offset + point - distance) * factor - point;
        };
        if (auto view = element.try_as<controls::ScrollViewer>())
        {
            auto impl = get_self<Viewer>(view);
            auto origin = impl->directOrigin;
            if (!origin) return;
            auto old = view.ZoomFactor();
            auto zoom = std::clamp(old * delta.Scale, view.MinZoomFactor(), view.MaxZoomFactor());
            if (final) zoom = impl->snap_zoom(zoom, origin.ZoomFactor());
            auto factor = zoom / old;
            auto x = transform(view.HorizontalOffset(), position.X, delta.Translation.X, factor);
            auto y = transform(view.VerticalOffset(), position.Y, delta.Translation.Y, factor);
            if (final)
            {
                if (x != origin.HorizontalOffset()) x = impl->snap(true, x, origin.HorizontalOffset(), zoom);
                if (y != origin.VerticalOffset()) y = impl->snap(false, y, origin.VerticalOffset(), zoom);
                impl->directOrigin = nullptr;
            }
            auto value = make<View>(std::clamp(x, 0., std::max(0., view.ExtentWidth() * factor - view.ViewportWidth())),
                std::clamp(y, 0., std::max(0., view.ExtentHeight() * factor - view.ViewportHeight())), zoom);
            impl->apply(value, value, !final, motion.inertial);
            if (final)
                impl->raise<Notification>(L"Microsoft.UI.Xaml.Controls.ScrollViewer.DirectManipulationCompleted",
                    view, Object{ nullptr });
        }
        else
        {
            auto part = element.as<controls::Primitives::ScrollPresenter>();
            auto impl = get_self<Presenter>(part);
            if (motion.inertial && !final) impl->transition(State::Inertia);
            auto zoom = impl->zoom * delta.Scale;
            if (final && motion.cumulative.Scale != 1) zoom = float(impl->snapped(zoom, 2));
            auto minimum = std::max(0.f, float(part.MinZoomFactor()));
            zoom = std::clamp(zoom, minimum, std::max(minimum, float(part.MaxZoomFactor())));
            auto factor = zoom / impl->zoom;
            auto x = transform(impl->x, position.X, delta.Translation.X, factor);
            auto y = transform(impl->y, position.Y, delta.Translation.Y, factor);
            if (final)
            {
                // Resolve content-coordinate snap points at the final scale.
                if (motion.cumulative.Translation.X && factor > 0) x = impl->snapped(x / factor, 0) * factor;
                if (motion.cumulative.Translation.Y && factor > 0) y = impl->snapped(y / factor, 1) * factor;
            }
            impl->apply(x, y, zoom);
            if (final)
            {
                if (impl->tracker)
                {
                    impl->tracker.TryUpdateScale(zoom, {});
                    impl->tracker.TryUpdatePosition({ float(impl->x), float(impl->y), 0 });
                }
                impl->transition(State::Idle);
            }
        }
    }
}
