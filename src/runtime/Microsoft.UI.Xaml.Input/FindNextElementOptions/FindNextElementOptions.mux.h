// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.FindNextElementOptions.g.h"
#include "runtime/winrt/Host.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct FindNextElementOptions : mux::runtime::Tracked<FindNextElementOptions, FindNextElementOptionsT<FindNextElementOptions, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Rect = mux::runtime::Rect;
        using Strategy = Input::XYFocusNavigationStrategyOverride;
        Xaml::DependencyObject SearchRoot() { return root.get(); }
        void SearchRoot(Xaml::DependencyObject const& value) { root.set(value); }
        Rect ExclusionRect() { return excluded; }
        void ExclusionRect(Rect const& value) { excluded = value; }
        Rect HintRect() { return hint; }
        void HintRect(Rect const& value) { hint = value; }
        Strategy XYFocusNavigationStrategyOverride() { return strategy; }
        void XYFocusNavigationStrategyOverride(Strategy value) { strategy = value; }
        Rect hint{}, excluded{};
        Strategy strategy{};
        mux::runtime::tracker_ref<Xaml::DependencyObject> root{ tracking };
    };
}
