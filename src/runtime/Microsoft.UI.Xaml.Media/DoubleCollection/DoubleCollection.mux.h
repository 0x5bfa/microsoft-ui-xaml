// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.DoubleCollection.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/Geometry/GeometryCollections.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct DoubleCollection : mux::runtime::geometry::ValueList<DoubleCollection, double,
        DoubleCollectionT<DoubleCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
    };
}
