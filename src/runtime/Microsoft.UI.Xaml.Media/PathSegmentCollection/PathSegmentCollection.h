// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.PathSegmentCollection.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/Geometry/GeometryCollections.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct PathSegmentCollection : mux::runtime::geometry::ObjectList<PathSegmentCollection, Media::PathSegment,
        PathSegmentCollectionT<PathSegmentCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
    };
}
