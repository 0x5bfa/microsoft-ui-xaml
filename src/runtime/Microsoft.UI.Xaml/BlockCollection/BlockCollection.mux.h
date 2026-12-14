// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Documents.BlockCollection.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Documents::implementation
{
    struct BlockCollection : mux::runtime::TrackedVector<BlockCollection, Documents::Block,
        BlockCollectionT<BlockCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        void attach(Xaml::DependencyObject const& parent);
        weak_ref<Xaml::DependencyObject> owner;
    };
}
