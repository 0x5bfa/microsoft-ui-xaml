// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "WindowCreatedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    WindowCreatedEventArgs::WindowCreatedEventArgs(Xaml::Window const& value) { window.set(value); }

    Xaml::Window WindowCreatedEventArgs::Window() const { return window.get(); }
}
