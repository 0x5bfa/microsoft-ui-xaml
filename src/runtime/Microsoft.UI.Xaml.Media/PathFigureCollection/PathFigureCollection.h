// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.PathFigureCollection.g.h"
#include "runtime/Microsoft.UI.Xaml.Media/Geometry/GeometryCollections.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct PathFigureCollection : mux::runtime::geometry::ObjectList<PathFigureCollection, Media::PathFigure,
        PathFigureCollectionT<PathFigureCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
    };
}
