// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "BringIntoViewOptions.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct BringIntoViewOptions : mux::runtime::Tracked<BringIntoViewOptions, BringIntoViewOptionsT<BringIntoViewOptions, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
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
        using Region = winrt::Windows::Foundation::IReference<winrt::Windows::Foundation::Rect>;
        Region TargetRect();
        void TargetRect(Region const& value);
        void HorizontalAlignmentRatio(double value);
        void VerticalAlignmentRatio(double value);
        Region rect{ nullptr };
    };
}
