// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WindowEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct WindowEventArgs : WindowEventArgsT<WindowEventArgs>
    {
        bool Handled() const { return handled; }
        void Handled(bool value) { handled = value; }

    private:
        bool handled{};
    };
}
