// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "runtime/winrt/Host.h"

#include "Input.KeyRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct KeyRoutedEventArgs : KeyRoutedEventArgsT<KeyRoutedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        mux::runtime::Key Key() { return key; }
        mux::runtime::Key OriginalKey() { return key; }
        winrt::Windows::UI::Core::CorePhysicalKeyStatus KeyStatus() { return status; }
        bool Handled() { return handled; }
        void Handled(bool value) { handled = value; }
        hstring DeviceId() { return {}; }
        bool handled{};
        mux::runtime::Key key{};
        winrt::Windows::UI::Core::CorePhysicalKeyStatus status{};
    };
}
