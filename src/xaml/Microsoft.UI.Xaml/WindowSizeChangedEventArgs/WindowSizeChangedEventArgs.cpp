// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "WindowSizeChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    WindowSizeChangedEventArgs::WindowSizeChangedEventArgs(winrt::Windows::Foundation::Size const& value) : size(value) {}

    winrt::Windows::Foundation::Size WindowSizeChangedEventArgs::Size() const { return size; }

    bool WindowSizeChangedEventArgs::Handled() const { return handled; }

    void WindowSizeChangedEventArgs::Handled(bool value) { handled = value; }
}
