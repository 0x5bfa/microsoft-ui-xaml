// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "BringIntoViewRequestedEventArgs.g.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct BringIntoViewRequestedEventArgs : BringIntoViewRequestedEventArgsT<BringIntoViewRequestedEventArgs, RoutedEventArgs>
    {
        bool AnimationDesired();
        void AnimationDesired(bool value);
        double HorizontalAlignmentRatio();
        double VerticalAlignmentRatio();
        double HorizontalOffset();
        double VerticalOffset();
        void HorizontalOffset(double value);
        void VerticalOffset(double value);
        bool animate{};
        double horizontal{ NAN }, vertical{ NAN }, x{}, y{};
        using Rect = winrt::Windows::Foundation::Rect;
        Rect TargetRect();
        void TargetRect(Rect const& value);
        Xaml::UIElement TargetElement();
        void TargetElement(Xaml::UIElement const& value);
        bool Handled();
        void Handled(bool value);
        bool handled{};
        Rect rect{};
        mux::runtime::tracker_ref<Xaml::UIElement> target{ tracking };
    };
}
