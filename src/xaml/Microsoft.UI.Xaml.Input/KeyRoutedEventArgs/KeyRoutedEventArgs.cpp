// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.KeyRoutedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    mux::runtime::Key KeyRoutedEventArgs::Key() { return key; }

    mux::runtime::Key KeyRoutedEventArgs::OriginalKey() { return key; }

    winrt::Windows::UI::Core::CorePhysicalKeyStatus KeyRoutedEventArgs::KeyStatus() { return status; }

    bool KeyRoutedEventArgs::Handled() { return handled; }

    void KeyRoutedEventArgs::Handled(bool value) { handled = value; }

    hstring KeyRoutedEventArgs::DeviceId() { return {}; }
}
