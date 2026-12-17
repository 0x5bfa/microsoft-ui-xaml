// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "WindowVisibilityChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    WindowVisibilityChangedEventArgs::WindowVisibilityChangedEventArgs(bool const& value) : visible(value) {}

    bool WindowVisibilityChangedEventArgs::Visible() const { return visible; }

    bool WindowVisibilityChangedEventArgs::Handled() const { return handled; }

    void WindowVisibilityChangedEventArgs::Handled(bool value) { handled = value; }
}
