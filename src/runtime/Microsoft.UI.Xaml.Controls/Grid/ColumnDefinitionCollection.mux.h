// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ColumnDefinitionCollection.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ColumnDefinitionCollection : mux::runtime::TrackedVector<ColumnDefinitionCollection, Controls::ColumnDefinition,
        ColumnDefinitionCollectionT<ColumnDefinitionCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {

    };
}
