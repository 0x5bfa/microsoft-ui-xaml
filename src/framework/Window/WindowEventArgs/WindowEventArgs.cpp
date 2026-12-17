// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "WindowEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    bool WindowEventArgs::Handled() const { return handled; }

    void WindowEventArgs::Handled(bool value) { handled = value; }
}
