// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.UIElementCollection.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct UIElementCollection : mux::runtime::TrackedVector<UIElementCollection, Xaml::UIElement,
        UIElementCollectionT<UIElementCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {

    };
}
