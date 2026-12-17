// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollContentPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollContentPresenter : generated::ScrollContentPresenterT<ScrollContentPresenter>
    {
        Object ScrollOwner() { return owner.get(); }
        void ScrollOwner(Object const& value) { owner = value.try_as<Controls::ScrollViewer>(); }
        weak_ref<Controls::ScrollViewer> owner;
        bool horizontal{}, vertical{};
        bool CanHorizontallyScroll() { return horizontal; }
        void CanHorizontallyScroll(bool value) { horizontal = value; InvalidateMeasure(); }
        bool CanVerticallyScroll() { return vertical; }
        void CanVerticallyScroll(bool value) { vertical = value; InvalidateMeasure(); }
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        double ExtentWidth() { auto view = owner.get(); return view ? view.ExtentWidth() : 0.; }
        double ExtentHeight() { auto view = owner.get(); return view ? view.ExtentHeight() : 0.; }
        double ViewportWidth() { auto view = owner.get(); return view ? view.ViewportWidth() : 0.; }
        double ViewportHeight() { auto view = owner.get(); return view ? view.ViewportHeight() : 0.; }
        double HorizontalOffset() { auto view = owner.get(); return view ? view.HorizontalOffset() : 0.; }
        double VerticalOffset() { auto view = owner.get(); return view ? view.VerticalOffset() : 0.; }
        void SetVerticalOffset(double y) { if (auto view = owner.get()) view.ScrollToVerticalOffset(y); }
        void SetHorizontalOffset(double x) { if (auto view = owner.get()) view.ScrollToHorizontalOffset(x); }
        void LineUp() { SetVerticalOffset(VerticalOffset() - 16); }
        void LineDown() { SetVerticalOffset(VerticalOffset() + 16); }
        void LineLeft() { SetHorizontalOffset(HorizontalOffset() - 16); }
        void LineRight() { SetHorizontalOffset(HorizontalOffset() + 16); }
        void PageUp() { SetVerticalOffset(VerticalOffset() - ViewportHeight()); }
        void PageDown() { SetVerticalOffset(VerticalOffset() + ViewportHeight()); }
        void PageLeft() { SetHorizontalOffset(HorizontalOffset() - ViewportWidth()); }
        void PageRight() { SetHorizontalOffset(HorizontalOffset() + ViewportWidth()); }
        void MouseWheelUp() { SetVerticalOffset(VerticalOffset() - 48); }
        void MouseWheelDown() { SetVerticalOffset(VerticalOffset() + 48); }
        void MouseWheelLeft() { SetHorizontalOffset(HorizontalOffset() - 48); }
        void MouseWheelRight() { SetHorizontalOffset(HorizontalOffset() + 48); }
        Rect MakeVisible(Visual const&, Rect const&);
    };
}
