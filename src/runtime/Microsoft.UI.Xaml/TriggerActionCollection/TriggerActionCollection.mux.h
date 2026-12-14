// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "TriggerActionCollection.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct TriggerActionCollection : mux::runtime::TrackedVector<TriggerActionCollection, Xaml::TriggerAction,
        TriggerActionCollectionT<TriggerActionCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
    };
}
