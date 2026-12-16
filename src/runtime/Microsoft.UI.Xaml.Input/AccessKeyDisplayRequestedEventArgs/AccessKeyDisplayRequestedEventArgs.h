// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.AccessKeyDisplayRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct AccessKeyDisplayRequestedEventArgs : mux::runtime::Tracked<AccessKeyDisplayRequestedEventArgs, AccessKeyDisplayRequestedEventArgsT<AccessKeyDisplayRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        AccessKeyDisplayRequestedEventArgs() = default;
        explicit AccessKeyDisplayRequestedEventArgs(hstring const& text) : keys(text) {}
        hstring PressedKeys() { return keys; }
        hstring keys;
    };
}
