// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SemanticZoomViewChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SemanticZoomViewChangedEventArgs : mux::runtime::Tracked<SemanticZoomViewChangedEventArgs,
        SemanticZoomViewChangedEventArgsT<SemanticZoomViewChangedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Location = Controls::SemanticZoomLocation;
        bool IsSourceZoomedInView();
        void IsSourceZoomedInView(bool value);
        Location SourceItem();
        void SourceItem(Location const& value);
        Location DestinationItem();
        void DestinationItem(Location const& value);

    private:
        bool zoomedIn{};
        mux::runtime::tracker_ref<Location> source{ tracking }, destination{ tracking };
    };
}
