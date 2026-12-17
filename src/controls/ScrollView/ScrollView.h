// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollView : generated::ScrollViewT<ScrollView>
    {
        static ScrollingContentOrientation DefaultContentOrientation();
        static ScrollingScrollBarVisibility DefaultHorizontalScrollBarVisibility();
        static ScrollingScrollBarVisibility DefaultVerticalScrollBarVisibility();
        static Xaml::Visibility DefaultComputedHorizontalScrollBarVisibility();
        static Xaml::Visibility DefaultComputedVerticalScrollBarVisibility();
        static ScrollingChainMode DefaultHorizontalScrollChainMode();
        static ScrollingChainMode DefaultVerticalScrollChainMode();
        static ScrollingRailMode DefaultHorizontalScrollRailMode();
        static ScrollingRailMode DefaultVerticalScrollRailMode();
        static ScrollingChainMode DefaultZoomChainMode();
        static ScrollingInputKinds DefaultIgnoredInputKinds();
        static double DefaultHorizontalAnchorRatio();
        static double DefaultVerticalAnchorRatio();
        static bool DefaultCanContentRenderOutsideBounds();
        static ScrollingScrollMode DefaultHorizontalScrollMode();
        static ScrollingScrollMode DefaultVerticalScrollMode();
        static ScrollingScrollMode DefaultComputedHorizontalScrollMode();
        static ScrollingScrollMode DefaultComputedVerticalScrollMode();
        static ScrollingZoomMode DefaultZoomMode();
        static double DefaultMinZoomFactor();
        static double DefaultMaxZoomFactor();
        static void ValidateZoomFactoryBoundary(double value);
        static void ValidateAnchorRatio(double value);
        using Presenter = Primitives::ScrollPresenter;
        using Controller = Primitives::IScrollController;
        using Bar = Primitives::ScrollBar;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void update_state(bool) override;
        winrt::Windows::Foundation::IReference<bool> autoHide{ nullptr };

        double HorizontalOffset();
        double VerticalOffset();
        float ZoomFactor();
        double ExtentWidth();
        double ExtentHeight();
        double ViewportWidth();
        double ViewportHeight();
        double ScrollableWidth();
        double ScrollableHeight();
        ScrollingInteractionState State();
        UI::Composition::CompositionPropertySet ExpressionAnimationSources();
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
        void detach();
        void sync();
        void indicators(bool touch);
        void attach(Visual const&, bool);
        weak_ref<Presenter> fallback;
        weak_ref<Visual> horizontal, vertical, separator;
        Controller::CanScrollChanged_revoker horizontalMode, verticalMode;
        Controller::IsScrollingWithMouseChanged_revoker horizontalMouse, verticalMouse;
        int64_t horizontalToken{}, verticalToken{};
        bool over{}, showing{}, touchIndicator{};
        UI::Dispatching::DispatcherQueueTimer hide{ nullptr };
        Presenter::ExtentChanged_revoker onExtentChanged;
        Presenter::StateChanged_revoker onStateChanged;
        Presenter::ViewChanged_revoker onViewChanged;
        Presenter::ScrollAnimationStarting_revoker onScrollAnimationStarting;
        Presenter::ZoomAnimationStarting_revoker onZoomAnimationStarting;
        Presenter::ScrollCompleted_revoker onScrollCompleted;
        Presenter::ZoomCompleted_revoker onZoomCompleted;
        Presenter::BringingIntoView_revoker onBringingIntoView;
        Presenter::AnchorRequested_revoker onAnchorRequested;
#if __has_include("Controls.ScrollingScrollStartingEventArgs.g.h")
        Presenter::ScrollStarting_revoker onScrollStarting;
        Presenter::ZoomStarting_revoker onZoomStarting;
#endif
    };
}
