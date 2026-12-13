// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "WindowActivatedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct WindowActivatedEventArgs : WindowActivatedEventArgsT<WindowActivatedEventArgs>
    {
        explicit WindowActivatedEventArgs(Xaml::WindowActivationState const& value) : state(value) {}
        Xaml::WindowActivationState WindowActivationState() const { return state; }
        bool Handled() const { return handled; }
        void Handled(bool value) { handled = value; }

    private:
        Xaml::WindowActivationState state;
        bool handled{};
    };
}
