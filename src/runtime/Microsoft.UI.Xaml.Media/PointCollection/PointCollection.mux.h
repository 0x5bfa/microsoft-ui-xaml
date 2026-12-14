// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.PointCollection.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/Geometry/GeometryCollections.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct PointCollection : mux::runtime::geometry::ValueList<PointCollection, winrt::Windows::Foundation::Point,
        PointCollectionT<PointCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
    };
}
