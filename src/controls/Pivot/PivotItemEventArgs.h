// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.PivotItemEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PivotItemEventArgs : mux::runtime::Tracked<PivotItemEventArgs, PivotItemEventArgsT<PivotItemEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        Controls::PivotItem Item();
        void Item(Controls::PivotItem const& value);
    private:
        mux::runtime::tracker_ref<Controls::PivotItem> item{ tracking };
    };
}
