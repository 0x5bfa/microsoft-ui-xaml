// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.AccessKeyInvokedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct AccessKeyInvokedEventArgs : mux::runtime::Tracked<AccessKeyInvokedEventArgs, AccessKeyInvokedEventArgsT<AccessKeyInvokedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        bool Handled() { return handled; }
        void Handled(bool value) { handled = value; }
        bool handled{};
    };
}
