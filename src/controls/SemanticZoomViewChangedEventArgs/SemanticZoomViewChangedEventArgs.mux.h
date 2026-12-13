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
        bool IsSourceZoomedInView() { return zoomedIn; }
        void IsSourceZoomedInView(bool value) { zoomedIn = value; }
        Location SourceItem() { return source.get(); }
        void SourceItem(Location const& value) { source.set(value); }
        Location DestinationItem() { return destination.get(); }
        void DestinationItem(Location const& value) { destination.set(value); }

    private:
        bool zoomedIn{};
        mux::runtime::tracker_ref<Location> source{ tracking }, destination{ tracking };
    };
}
