// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.FindNextElementOptions.g.h"
#include "core/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct FindNextElementOptions : mux::runtime::Tracked<FindNextElementOptions, FindNextElementOptionsT<FindNextElementOptions, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Rect = mux::runtime::Rect;
        using Strategy = Input::XYFocusNavigationStrategyOverride;
        Xaml::DependencyObject SearchRoot();
        void SearchRoot(Xaml::DependencyObject const& value);
        Rect ExclusionRect();
        void ExclusionRect(Rect const& value);
        Rect HintRect();
        void HintRect(Rect const& value);
        Strategy XYFocusNavigationStrategyOverride();
        void XYFocusNavigationStrategyOverride(Strategy value);
        Rect hint{}, excluded{};
        Strategy strategy{};
        mux::runtime::tracker_ref<Xaml::DependencyObject> root{ tracking };
    };
}
