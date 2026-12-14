// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.PasswordBoxPasswordChangingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PasswordBoxPasswordChangingEventArgs : PasswordBoxPasswordChangingEventArgsT<PasswordBoxPasswordChangingEventArgs>
    {
        explicit PasswordBoxPasswordChangingEventArgs(bool value) : changing(value) {}
        bool IsContentChanging() const { return changing; }
    private:
        bool const changing;
    };
}
