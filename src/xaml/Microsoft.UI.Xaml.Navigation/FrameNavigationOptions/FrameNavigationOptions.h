// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Navigation.FrameNavigationOptions.g.h"

namespace winrt::Microsoft::UI::Xaml::Navigation::implementation
{
    struct FrameNavigationOptions : mux::runtime::Tracked<FrameNavigationOptions,
        FrameNavigationOptionsT<FrameNavigationOptions, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Transition = Media::Animation::NavigationTransitionInfo;

        bool IsNavigationStackEnabled();
        void IsNavigationStackEnabled(bool value);
        Transition TransitionInfoOverride();
        void TransitionInfoOverride(Transition const& value);

    private:
        bool enabled{};
        mux::runtime::tracker_ref<Transition> transition{ tracking };
    };
}
