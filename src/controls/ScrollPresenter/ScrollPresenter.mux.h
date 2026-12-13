// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Composition.Interactions.h>
#include "Controls.Primitives.ScrollPresenter.mux.g.h"

#include <winrt/Microsoft.UI.Private.Controls.h>

namespace winrt::Microsoft::UI::Private::Controls::implementation { struct ScrollPresenterTestHooks; }

namespace mux::runtime { struct DirectManipulation; }

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ScrollPresenter : generated::ScrollPresenterT<ScrollPresenter>
    {
        static auto DefaultContentOrientation() { return ScrollingContentOrientation::Both; }
        static auto DefaultHorizontalScrollChainMode() { return ScrollingChainMode::Auto; }
        static auto DefaultVerticalScrollChainMode() { return ScrollingChainMode::Auto; }
        static auto DefaultHorizontalScrollRailMode() { return ScrollingRailMode::Enabled; }
        static auto DefaultVerticalScrollRailMode() { return ScrollingRailMode::Enabled; }
        static auto DefaultZoomChainMode() { return ScrollingChainMode::Auto; }
        static auto DefaultIgnoredInputKinds() { return ScrollingInputKinds::None; }
        static double DefaultHorizontalAnchorRatio() { return 0.; }
        static double DefaultVerticalAnchorRatio() { return 0.; }
        static bool DefaultCanContentRenderOutsideBounds() { return false; }
        static auto DefaultHorizontalScrollMode() { return ScrollingScrollMode::Auto; }
        static auto DefaultVerticalScrollMode() { return ScrollingScrollMode::Auto; }
        static auto DefaultComputedHorizontalScrollMode() { return ScrollingScrollMode::Disabled; }
        static auto DefaultComputedVerticalScrollMode() { return ScrollingScrollMode::Disabled; }
        static auto DefaultZoomMode() { return ScrollingZoomMode::Disabled; }
        static double DefaultMinZoomFactor() { return .1; }
        static double DefaultMaxZoomFactor() { return 10.; }
        static void ValidateZoomFactoryBoundary(double value)
        {
            if (!std::isfinite(value)) throw hresult_invalid_argument(L"Zoom-factor boundary must be finite.");
        }
        static void ValidateAnchorRatio(double value)
        {
            if (value < 0 || value > 1) throw hresult_invalid_argument(L"Anchor ratio must be NaN or between 0 and 1.");
        }
        using Controller = Primitives::IScrollController;
        using Panning = Primitives::IScrollControllerPanningInfo;
        using Sources = UI::Composition::CompositionPropertySet;
        using ScrollPoints = winrt::Windows::Foundation::Collections::IVector<Primitives::ScrollSnapPointBase>;
        using ZoomPoints = winrt::Windows::Foundation::Collections::IVector<Primitives::ZoomSnapPointBase>;
        using Interaction = ScrollingInteractionState;
        using Tracker = UI::Composition::Interactions::InteractionTracker;
        using InputSource = UI::Composition::Interactions::VisualInteractionSource;

        ScrollPresenter();
        ~ScrollPresenter();
        Peer OnCreateAutomationPeer() override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Visuals children() override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        void paint(Surface&, Rect const&, double) override;
        void class_PointerPressed(Input::PointerRoutedEventArgs const&) override;
        void class_PointerWheelChanged(Input::PointerRoutedEventArgs const&) override;
        void class_KeyDown(Input::KeyRoutedEventArgs const&) override;

        double HorizontalOffset() { return x; }
        double VerticalOffset() { return y; }
        float ZoomFactor() { return zoom; }
        double ExtentWidth() { return extent.Width; }
        double ExtentHeight() { return extent.Height; }
        double ViewportWidth() { return viewport.Width; }
        double ViewportHeight() { return viewport.Height; }
        double ScrollableWidth() { return std::max(0., ExtentWidth() * zoom - ViewportWidth()); }
        double ScrollableHeight() { return std::max(0., ExtentHeight() * zoom - ViewportHeight()); }
        Interaction State() { return state; }
        Sources ExpressionAnimationSources();
        ScrollPoints HorizontalSnapPoints() { return horizontalPoints; }
        ScrollPoints VerticalSnapPoints() { return verticalPoints; }
        ZoomPoints ZoomSnapPoints() { return zoomPoints; }
        Controller HorizontalScrollController() { return horizontal.controller.get(); }
        Controller VerticalScrollController() { return vertical.controller.get(); }
        void HorizontalScrollController(Controller const& value) { attach(horizontal, value, true); }
        void VerticalScrollController(Controller const& value) { attach(vertical, value, false); }

        using Point = winrt::Windows::Foundation::Numerics::float2;
        using Center = winrt::Windows::Foundation::IReference<Point>;
        using Decay = winrt::Windows::Foundation::IReference<float>;
        int32_t ScrollTo(double, double, ScrollingScrollOptions const& = nullptr);
        int32_t ScrollBy(double, double, ScrollingScrollOptions const& = nullptr);
        int32_t AddScrollVelocity(Point const&, Center const&);
        int32_t ZoomTo(float, Center const&, ScrollingZoomOptions const& = nullptr);
        int32_t ZoomBy(float, Center const&, ScrollingZoomOptions const& = nullptr);
        int32_t AddZoomVelocity(float, Center const&, Decay const&);
        Visual CurrentAnchor();
        void RegisterAnchorCandidate(Visual const&);
        void UnregisterAnchorCandidate(Visual const&);

    private:
        friend struct ::mux::runtime::DirectManipulation;
        friend struct ScrollTrackerOwner;
        friend struct UI::Private::Controls::implementation::ScrollPresenterTestHooks;
        using Result = UI::Private::Controls::ScrollPresenterViewChangeResult;
        void start_expression(int index);
        Point layoutOffset{};
        Point limits[2]{ { NAN, NAN }, { NAN, NAN } };
        hstring expressions[3]{
            L"Vector3(-it.Position.X + (it.Scale - 1.0) * adjustment.X, -it.Position.Y + (it.Scale - 1.0) * adjustment.Y, 0.0)",
            L"Vector3(0.0, 0.0, 0.0)",
            L"Vector3(Max(0.0, data.Extent.X * this.Target.Scale - data.Viewport.X), "
            L"Max(0.0, data.Extent.Y * this.Target.Scale - data.Viewport.Y), 0.0)"
        };
        struct Axis
        {
            mux::runtime::tracker_ref<Controller> controller;
            Controller::ScrollToRequested_revoker to;
            Controller::ScrollByRequested_revoker by;
            Controller::AddScrollVelocityRequested_revoker velocity;
            Panning::Changed_revoker changed;
            Panning::PanRequested_revoker pan;
            Sources sources{ nullptr };
            InputSource input{ nullptr };
            explicit Axis(mux::runtime::Lifetime& owner) : controller(owner) {}
        };
        struct Request
        {
            int32_t id;
            bool scale;
            weak_ref<Controller> source;
        };
        using Presenter = Primitives::ScrollPresenter;
        Presenter presenter() { return self().as<Presenter>(); }
        template<class Args> void emit(std::wstring_view name, Args const& args)
        {
            raise<winrt::Windows::Foundation::TypedEventHandler<Presenter, Args>>(name, presenter(), args);
        }
        void attach(Axis&, Controller const&, bool);
        void panning(Axis&, bool);
        void refresh();
        void sync_controls();
        void sync_tracker();
        void ensure_tracker();
        void apply(double, double, float);
        void transition(Interaction);
        void finish(int32_t request, bool through, Result result = Result::Completed);
        int32_t next_id() { return correlation = correlation == INT32_MAX ? 0 : correlation + 1; }
        int32_t scroll(double, double, ScrollingScrollOptions const&, Controller const&, int32_t id);
        int32_t velocity(Point const&, Center const&, Controller const&);
        void bring(Xaml::BringIntoViewRequestedEventArgs const&);
        Point center(Center const&);
        void remember(int32_t, Request const&, bool unchanged);
        int32_t zoom_to(float, Center const&, ScrollingZoomOptions const&, int32_t);
        double snapped(double, int dimension);
        void configure_snap_points();
        void arrange_child(Visual const&);
        Size extent{}, viewport{};
        double x{}, y{};
        float zoom{ 1 };
        Interaction state{ Interaction::Idle };
        Axis horizontal{ tracking }, vertical{ tracking };
        Tracker tracker{ nullptr };
        InputSource input{ nullptr };
        Sources sources{ nullptr };
        std::map<int32_t, Request> requests;
        int32_t correlation{};
        std::vector<weak_ref<Visual>> anchors;
        ScrollPoints horizontalPoints{ nullptr }, verticalPoints{ nullptr };
        ZoomPoints zoomPoints{ nullptr };
        bool snapDirty{ true };
        bool ready{};
        std::vector<std::function<void()>> deferred;
        weak_ref<Visual> selected;
        Rect previousAnchor{};
    };
}
