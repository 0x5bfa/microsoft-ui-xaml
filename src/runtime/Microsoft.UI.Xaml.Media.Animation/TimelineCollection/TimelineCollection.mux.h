// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.TimelineCollection.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct TimelineCollection : mux::runtime::TrackedVector<TimelineCollection, Animation::Timeline,
        TimelineCollectionT<TimelineCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
    };
}
