// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollContentPresenter.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollContentPresenter : generated::ScrollContentPresenterT<ScrollContentPresenter>
    {
        Object ScrollOwner();
        void ScrollOwner(Object const& value);
        weak_ref<Controls::ScrollViewer> owner;
        bool horizontal{}, vertical{};
        bool CanHorizontallyScroll();
        void CanHorizontallyScroll(bool value);
        bool CanVerticallyScroll();
        void CanVerticallyScroll(bool value);
        Size MeasureOverride(Size const&) override;
        Size ArrangeOverride(Size const&) override;
        double ExtentWidth();
        double ExtentHeight();
        double ViewportWidth();
        double ViewportHeight();
        double HorizontalOffset();
        double VerticalOffset();
        void SetVerticalOffset(double y);
        void SetHorizontalOffset(double x);
        void LineUp();
        void LineDown();
        void LineLeft();
        void LineRight();
        void PageUp();
        void PageDown();
        void PageLeft();
        void PageRight();
        void MouseWheelUp();
        void MouseWheelDown();
        void MouseWheelLeft();
        void MouseWheelRight();
        Rect MakeVisible(Visual const&, Rect const&);
    };
}
