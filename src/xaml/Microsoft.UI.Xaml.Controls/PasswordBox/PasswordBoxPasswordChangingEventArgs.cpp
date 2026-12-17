// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.PasswordBoxPasswordChangingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    PasswordBoxPasswordChangingEventArgs::PasswordBoxPasswordChangingEventArgs(bool value) : changing(value) {}

    bool PasswordBoxPasswordChangingEventArgs::IsContentChanging() const { return changing; }
}
