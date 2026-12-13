// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.HasValidationErrorsChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct HasValidationErrorsChangedEventArgs : HasValidationErrorsChangedEventArgsT<HasValidationErrorsChangedEventArgs>
    {
        explicit HasValidationErrorsChangedEventArgs(bool value) : value(value) {}
        bool NewValue() const { return value; }
    private:
        bool const value;
    };
}
