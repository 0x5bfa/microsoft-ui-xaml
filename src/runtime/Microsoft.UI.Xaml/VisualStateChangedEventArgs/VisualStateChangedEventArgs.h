// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "VisualStateChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct VisualStateChangedEventArgs : mux::runtime::Tracked<VisualStateChangedEventArgs, VisualStateChangedEventArgsT<VisualStateChangedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        Xaml::VisualState OldState() { return previous.get(); }
        Xaml::VisualState NewState() { return next.get(); }
        void OldState(Xaml::VisualState const& value) { previous.set(value); }
        void NewState(Xaml::VisualState const& value) { next.set(value); }
        Controls::Control Control() { return owner.get(); }
        void Control(Controls::Control const& value) { owner.set(value); }
        mux::runtime::tracker_ref<Xaml::VisualState> previous{ tracking }, next{ tracking };
        mux::runtime::tracker_ref<Controls::Control> owner{ tracking };
    };
}
