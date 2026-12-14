// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "BringIntoViewRequestedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct BringIntoViewRequestedEventArgs : BringIntoViewRequestedEventArgsT<BringIntoViewRequestedEventArgs, RoutedEventArgs>
    {
        bool AnimationDesired() { return animate; }
        void AnimationDesired(bool value) { animate = value; }
        double HorizontalAlignmentRatio() { return horizontal; }
        double VerticalAlignmentRatio() { return vertical; }
        double HorizontalOffset() { return x; }
        double VerticalOffset() { return y; }
        void HorizontalOffset(double value)
        {
            if (!std::isfinite(value)) throw hresult_invalid_argument();
            x = value;
        }
        void VerticalOffset(double value)
        {
            if (!std::isfinite(value)) throw hresult_invalid_argument();
            y = value;
        }
        bool animate{};
        double horizontal{ NAN }, vertical{ NAN }, x{}, y{};
        using Rect = winrt::Windows::Foundation::Rect;
        Rect TargetRect() { return rect; }
        void TargetRect(Rect const& value) { rect = value; }
        Xaml::UIElement TargetElement() { return target.get(); }
        void TargetElement(Xaml::UIElement const& value)
        {
            if (!value) throw hresult_invalid_argument();
            target.set(value);
        }
        bool Handled() { return handled; }
        void Handled(bool value) { handled = value; }
        bool handled{};
        Rect rect{};
        mux::runtime::tracker_ref<Xaml::UIElement> target{ tracking };
    };
}
