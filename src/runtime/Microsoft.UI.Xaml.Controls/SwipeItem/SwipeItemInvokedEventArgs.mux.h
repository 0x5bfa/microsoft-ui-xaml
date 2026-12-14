// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SwipeItemInvokedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SwipeItemInvokedEventArgs : mux::runtime::Tracked<SwipeItemInvokedEventArgs,
        SwipeItemInvokedEventArgsT<SwipeItemInvokedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit SwipeItemInvokedEventArgs(Controls::SwipeControl const& owner) { control.set(owner); }
        Controls::SwipeControl SwipeControl() { return control.get(); }

    private:
        mux::runtime::tracker_ref<Controls::SwipeControl> control{ tracking };
    };
}
