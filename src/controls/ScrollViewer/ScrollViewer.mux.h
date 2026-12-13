// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollViewer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollViewer : generated::ScrollViewerT<ScrollViewer>
    {
        using Offset = winrt::Windows::Foundation::IReference<double>;
        using Zoom = winrt::Windows::Foundation::IReference<float>;
        static float DefaultZoomFactor() { return 1.f; }
        static float DefaultMinZoomFactor() { return .1f; }
        static float DefaultMaxZoomFactor() { return 10.f; }
        static auto DefaultVerticalScrollMode() { return Controls::ScrollMode::Enabled; }
        static auto DefaultHorizontalScrollMode() { return Controls::ScrollMode::Enabled; }
        static auto DefaultVerticalScrollBarVisibility() { return Controls::ScrollBarVisibility::Visible; }
        static auto DefaultComputedVerticalScrollBarVisibility() { return Xaml::Visibility::Collapsed; }
        static auto DefaultComputedHorizontalScrollBarVisibility() { return Xaml::Visibility::Collapsed; }
        bool ChangeView(Offset const&, Offset const&, Zoom const&, bool = false);
        void ScrollToHorizontalOffset(double x) { ChangeView(x, nullptr, nullptr); }
        void ScrollToVerticalOffset(double y) { ChangeView(nullptr, y, nullptr); }
        void ZoomToFactor(float scale) { ChangeView(nullptr, nullptr, scale); }
        void InvalidateScrollInfo() { InvalidateMeasure(); }
        void OnApplyTemplate() override;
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
    };
}
