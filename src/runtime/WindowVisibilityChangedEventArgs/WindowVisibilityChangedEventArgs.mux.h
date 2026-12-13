// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WindowVisibilityChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct WindowVisibilityChangedEventArgs : WindowVisibilityChangedEventArgsT<WindowVisibilityChangedEventArgs>
    {
        explicit WindowVisibilityChangedEventArgs(bool const& value) : visible(value) {}
        bool Visible() const { return visible; }
        bool Handled() const { return handled; }
        void Handled(bool value) { handled = value; }

    private:
        bool visible;
        bool handled{};
    };
}
