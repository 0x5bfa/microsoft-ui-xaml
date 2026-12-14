// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WindowCreatedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct WindowCreatedEventArgs : mux::runtime::Tracked<WindowCreatedEventArgs,
        WindowCreatedEventArgsT<WindowCreatedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit WindowCreatedEventArgs(Xaml::Window const& value) { window.set(value); }
        Xaml::Window Window() const { return window.get(); }

    private:
        mux::runtime::tracker_ref<Xaml::Window> window{ tracking };
    };
}
