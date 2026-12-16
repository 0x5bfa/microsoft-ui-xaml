// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WindowSizeChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct WindowSizeChangedEventArgs : WindowSizeChangedEventArgsT<WindowSizeChangedEventArgs>
    {
        explicit WindowSizeChangedEventArgs(winrt::Windows::Foundation::Size const& value) : size(value) {}
        winrt::Windows::Foundation::Size Size() const { return size; }
        bool Handled() const { return handled; }
        void Handled(bool value) { handled = value; }

    private:
        winrt::Windows::Foundation::Size size;
        bool handled{};
    };
}
