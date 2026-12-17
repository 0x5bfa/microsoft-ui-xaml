// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "BringIntoViewRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    bool BringIntoViewRequestedEventArgs::AnimationDesired() { return animate; }

    void BringIntoViewRequestedEventArgs::AnimationDesired(bool value) { animate = value; }

    double BringIntoViewRequestedEventArgs::HorizontalAlignmentRatio() { return horizontal; }

    double BringIntoViewRequestedEventArgs::VerticalAlignmentRatio() { return vertical; }

    double BringIntoViewRequestedEventArgs::HorizontalOffset() { return x; }

    double BringIntoViewRequestedEventArgs::VerticalOffset() { return y; }

    void BringIntoViewRequestedEventArgs::HorizontalOffset(double value)
    {
            if (!std::isfinite(value)) throw hresult_invalid_argument();
            x = value;
        }

    void BringIntoViewRequestedEventArgs::VerticalOffset(double value)
    {
            if (!std::isfinite(value)) throw hresult_invalid_argument();
            y = value;
        }

    BringIntoViewRequestedEventArgs::Rect BringIntoViewRequestedEventArgs::TargetRect() { return rect; }

    void BringIntoViewRequestedEventArgs::TargetRect(Rect const& value) { rect = value; }

    Xaml::UIElement BringIntoViewRequestedEventArgs::TargetElement() { return target.get(); }

    void BringIntoViewRequestedEventArgs::TargetElement(Xaml::UIElement const& value)
    {
            if (!value) throw hresult_invalid_argument();
            target.set(value);
        }

    bool BringIntoViewRequestedEventArgs::Handled() { return handled; }

    void BringIntoViewRequestedEventArgs::Handled(bool value) { handled = value; }
}
