// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "BringIntoViewOptions.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct BringIntoViewOptions : mux::runtime::Tracked<BringIntoViewOptions, BringIntoViewOptionsT<BringIntoViewOptions, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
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
        using Region = winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::Rect>;
        Region TargetRect() { return rect; }
        void TargetRect(Region const& value) { rect = value; }
        void HorizontalAlignmentRatio(double value) { horizontal = std::isnan(value) ? value : std::clamp(value, 0., 1.); }
        void VerticalAlignmentRatio(double value) { vertical = std::isnan(value) ? value : std::clamp(value, 0., 1.); }
        Region rect{ nullptr };
    };
}
