// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollView : generated::ScrollViewT<ScrollView>
    {
        static auto DefaultContentOrientation() { return ScrollingContentOrientation::Vertical; }
        static auto DefaultHorizontalScrollBarVisibility() { return ScrollingScrollBarVisibility::Auto; }
        static auto DefaultVerticalScrollBarVisibility() { return ScrollingScrollBarVisibility::Auto; }
        static auto DefaultComputedHorizontalScrollBarVisibility() { return Xaml::Visibility::Collapsed; }
        static auto DefaultComputedVerticalScrollBarVisibility() { return Xaml::Visibility::Collapsed; }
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
