// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WindowCreatedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct WindowCreatedEventArgs : WindowCreatedEventArgsT<WindowCreatedEventArgs>
    {
        explicit WindowCreatedEventArgs(Xaml::Window const& value) : window(value) {}
        Xaml::Window Window() const { return window; }

    private:
        Xaml::Window window;
    };
}
