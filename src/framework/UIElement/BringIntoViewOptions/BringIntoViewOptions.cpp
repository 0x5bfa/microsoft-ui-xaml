// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "BringIntoViewOptions.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    bool BringIntoViewOptions::AnimationDesired() { return animate; }

    void BringIntoViewOptions::AnimationDesired(bool value) { animate = value; }

    double BringIntoViewOptions::HorizontalAlignmentRatio() { return horizontal; }

    double BringIntoViewOptions::VerticalAlignmentRatio() { return vertical; }

    double BringIntoViewOptions::HorizontalOffset() { return x; }

    double BringIntoViewOptions::VerticalOffset() { return y; }

    void BringIntoViewOptions::HorizontalOffset(double value)
    {
            if (!std::isfinite(value)) throw hresult_invalid_argument();
            x = value;
        }

    void BringIntoViewOptions::VerticalOffset(double value)
    {
            if (!std::isfinite(value)) throw hresult_invalid_argument();
            y = value;
        }

    BringIntoViewOptions::Region BringIntoViewOptions::TargetRect() { return rect; }

    void BringIntoViewOptions::TargetRect(Region const& value) { rect = value; }

    void BringIntoViewOptions::HorizontalAlignmentRatio(double value) { horizontal = std::isnan(value) ? value : std::clamp(value, 0., 1.); }

    void BringIntoViewOptions::VerticalAlignmentRatio(double value) { vertical = std::isnan(value) ? value : std::clamp(value, 0., 1.); }
}
