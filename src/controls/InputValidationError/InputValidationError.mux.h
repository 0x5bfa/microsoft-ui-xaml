// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InputValidationError.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InputValidationError : mux::runtime::Tracked<InputValidationError,
        InputValidationErrorT<InputValidationError, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit InputValidationError(hstring const& errorMessage) : message(errorMessage) {}
        hstring ErrorMessage() const { tracking.check_thread(); return message; }
    private:
        hstring const message;
    };
}
