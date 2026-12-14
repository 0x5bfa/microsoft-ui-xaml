// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

#include "Input.CharacterReceivedRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct CharacterReceivedRoutedEventArgs : CharacterReceivedRoutedEventArgsT<CharacterReceivedRoutedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        char16_t Character() { return character; }
        winrt::Windows::UI::Core::CorePhysicalKeyStatus KeyStatus() { return status; }
        bool Handled() { return handled; }
        void Handled(bool value) { handled = value; }
        char16_t character{};
        winrt::Windows::UI::Core::CorePhysicalKeyStatus status{};
        bool handled{};
    };
}
