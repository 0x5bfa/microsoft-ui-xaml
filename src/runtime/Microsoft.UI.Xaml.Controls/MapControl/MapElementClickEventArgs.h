// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MapElementClickEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MapElementClickEventArgs : mux::runtime::Tracked<MapElementClickEventArgs,
        MapElementClickEventArgsT<MapElementClickEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Point = winrt::Windows::Devices::Geolocation::Geopoint;
        MapElementClickEventArgs(Point const& point, Controls::MapElement const& item) : location(point)
        {
            element.set(item);
        }
        Point Location() const { return location; }
        Controls::MapElement Element() const { return element.get(); }

    private:
        Point location;
        mux::runtime::tracker_ref<Controls::MapElement> element{ tracking };
    };
}
