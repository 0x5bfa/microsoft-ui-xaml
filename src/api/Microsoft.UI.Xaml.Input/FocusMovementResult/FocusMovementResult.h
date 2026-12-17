// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.FocusMovementResult.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct FocusMovementResult : mux::runtime::Tracked<FocusMovementResult, FocusMovementResultT<FocusMovementResult, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit FocusMovementResult(bool success) : moved(success) {}
        bool Succeeded() { return moved; }
        bool moved;
    };
}
