// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Microsoft.UI.Composition.Interactions.h>
#include "Controls.ScrollViewer.mux.g.h"

namespace mux::runtime { struct DirectManipulation; }

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollViewer : generated::ScrollViewerT<ScrollViewer>
    {
        using Offset = winrt::Windows::Foundation::IReference<double>;
        using Zoom = winrt::Windows::Foundation::IReference<float>;
        static float DefaultZoomFactor();
        static float DefaultMinZoomFactor();
        static float DefaultMaxZoomFactor();
        static Controls::ScrollMode DefaultVerticalScrollMode();
        static Controls::ScrollMode DefaultHorizontalScrollMode();
        static Controls::ScrollBarVisibility DefaultVerticalScrollBarVisibility();
        static Xaml::Visibility DefaultComputedVerticalScrollBarVisibility();
        static Xaml::Visibility DefaultComputedHorizontalScrollBarVisibility();
        static bool DefaultIsHorizontalRailEnabled();
        static bool DefaultIsVerticalRailEnabled();
        static bool DefaultIsHorizontalScrollChainingEnabled();
        static bool DefaultIsVerticalScrollChainingEnabled();
        static bool DefaultIsZoomChainingEnabled();
        static SnapPointsType DefaultHorizontalSnapPointsType();
        static SnapPointsType DefaultVerticalSnapPointsType();
        static SnapPointsType DefaultZoomSnapPointsType();
        static bool DefaultIsScrollInertiaEnabled();
        static bool DefaultIsZoomInertiaEnabled();
        static bool DefaultBringIntoViewOnFocusChange();
        static Controls::ZoomMode DefaultZoomMode();
        ~ScrollViewer();
        void changing_root(bool) override;
        Peer OnCreateAutomationPeer() override;
        Object initial(Property const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        bool ChangeView(Offset const&, Offset const&, Zoom const&, bool = false);
        void ScrollToHorizontalOffset(double x);
        void ScrollToVerticalOffset(double y);
        void ZoomToFactor(float scale);
        void InvalidateScrollInfo();
        void OnApplyTemplate() override;
        void OnBringIntoViewRequested(Xaml::BringIntoViewRequestedEventArgs const&) override;
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        Rect viewport{ 0, 0, INFINITY, INFINITY };
        Size measure_content(Visual const&, Size, bool horizontal, bool vertical);
        Size arrange_content(Visual const&, Size);
        void OnPointerWheelChanged(Input::PointerRoutedEventArgs const&) override;
        Visual CurrentAnchor();
        void RegisterAnchorCandidate(Visual const&);
        void UnregisterAnchorCandidate(Visual const&);
        std::vector<weak_ref<Visual>> anchors;
        weak_ref<Controls::ScrollContentPresenter> presenter;

    private:
        friend struct ::mux::runtime::DirectManipulation;
        using View = Controls::ScrollViewerView;
        using Bar = Primitives::ScrollBar;
        Bar::Scroll_revoker xScroll, yScroll;
        weak_ref<Bar> xBar, yBar;
        winrt::Windows::Foundation::Collections::IVector<float> zoomPoints{ nullptr };
        UI::Dispatching::DispatcherQueueTimer timer{ nullptr };
        void apply(View const&, View const&, bool intermediate, bool inertia);
        void sync_bars();
        View directOrigin{ nullptr };
        struct Interaction;
        UI::Composition::Interactions::InteractionTracker tracker{ nullptr };
        UI::Composition::Interactions::IInteractionTrackerOwner interaction{ nullptr };
        UI::Composition::Interactions::VisualInteractionSource input{ nullptr };
        UI::Composition::CompositionPropertySet boundsData{ nullptr };
        void sync_input();
        void release_input() noexcept;
        bool manipulating();
        std::optional<double> dragStart[2];
        double snap(bool horizontal, double position, std::optional<double> origin = std::nullopt, float scale = 0);
        float snap_zoom(float factor, float origin);
        bool zoom_at(float factor, double x, double y);
        void from_bar(bool horizontal, Primitives::ScrollEventArgs const&);
    };
}
