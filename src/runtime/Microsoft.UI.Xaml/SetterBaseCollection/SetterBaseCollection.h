// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "SetterBaseCollection.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct SetterBaseCollection : mux::runtime::TrackedVector<SetterBaseCollection, Xaml::SetterBase,
        SetterBaseCollectionT<SetterBaseCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        bool IsSealed() { return !!validate; }
    };
}
