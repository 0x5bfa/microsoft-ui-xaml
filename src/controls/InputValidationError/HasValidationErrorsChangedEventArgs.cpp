// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.HasValidationErrorsChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    HasValidationErrorsChangedEventArgs::HasValidationErrorsChangedEventArgs(bool value) : value(value) {}

    bool HasValidationErrorsChangedEventArgs::NewValue() const { return value; }
}
