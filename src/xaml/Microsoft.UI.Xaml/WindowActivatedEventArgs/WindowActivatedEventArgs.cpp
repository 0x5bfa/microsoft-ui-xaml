// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "WindowActivatedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    WindowActivatedEventArgs::WindowActivatedEventArgs(Xaml::WindowActivationState const& value) : state(value) {}

    Xaml::WindowActivationState WindowActivatedEventArgs::WindowActivationState() const { return state; }

    bool WindowActivatedEventArgs::Handled() const { return handled; }

    void WindowActivatedEventArgs::Handled(bool value) { handled = value; }
}
