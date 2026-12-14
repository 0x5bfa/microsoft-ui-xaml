// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.GradientStopCollection.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    struct GradientStopCollection : mux::runtime::TrackedVector<GradientStopCollection, Media::GradientStop,
        GradientStopCollectionT<GradientStopCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        event<delegate<>> edited;
        GradientStopCollection() { changed = [this](auto const&, auto const&) { edited(); }; }
    };
}
