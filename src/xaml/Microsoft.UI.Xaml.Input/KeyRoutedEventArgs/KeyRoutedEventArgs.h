// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "xaml/hosting/Host.h"

#include "Input.KeyRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct KeyRoutedEventArgs : KeyRoutedEventArgsT<KeyRoutedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        mux::runtime::Key Key();
        mux::runtime::Key OriginalKey();
        winrt::Windows::UI::Core::CorePhysicalKeyStatus KeyStatus();
        bool Handled();
        void Handled(bool value);
        hstring DeviceId();
        bool handled{};
        mux::runtime::Key key{};
        winrt::Windows::UI::Core::CorePhysicalKeyStatus status{};
    };
}
