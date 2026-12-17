// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DragOperationDeferral.g.h"
#include "xaml/Microsoft.UI.Xaml/DragUI/DragTypes.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DragOperationDeferral : mux::runtime::Tracked<DragOperationDeferral, DragOperationDeferralT<DragOperationDeferral, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Pending = mux::runtime::drag::Pending;
        explicit DragOperationDeferral(std::shared_ptr<Pending> state);
        void Complete();
        std::shared_ptr<Pending> pending;
    };
}
