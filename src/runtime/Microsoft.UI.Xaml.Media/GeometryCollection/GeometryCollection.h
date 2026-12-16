// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.GeometryCollection.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/Geometry/GeometryCollections.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct GeometryCollection : mux::runtime::geometry::ObjectList<GeometryCollection, Media::Geometry,
        GeometryCollectionT<GeometryCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        GeometryCollection();
    };
}
