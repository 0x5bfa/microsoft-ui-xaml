// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.InputValidationErrorEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct InputValidationErrorEventArgs : mux::runtime::Tracked<InputValidationErrorEventArgs,
        InputValidationErrorEventArgsT<InputValidationErrorEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        InputValidationErrorEventArgs(Controls::InputValidationErrorEventAction change,
            Controls::InputValidationError const& value) : action(change)
        {
            error.set(value);
        }
        Controls::InputValidationErrorEventAction Action() const { tracking.check_thread(); return action; }
        Controls::InputValidationError Error() const { tracking.check_thread(); return error.get(); }
    private:
        Controls::InputValidationErrorEventAction const action;
        mux::runtime::tracker_ref<Controls::InputValidationError> error{ tracking };
    };
}
