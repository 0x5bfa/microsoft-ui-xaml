// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.InputValidationErrorEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InputValidationErrorEventArgs::InputValidationErrorEventArgs(Controls::InputValidationErrorEventAction change,
            Controls::InputValidationError const& value) : action(change)
        {
            error.set(value);
        }

    Controls::InputValidationErrorEventAction InputValidationErrorEventArgs::Action() const { tracking.check_thread(); return action; }

    Controls::InputValidationError InputValidationErrorEventArgs::Error() const { tracking.check_thread(); return error.get(); }
}
