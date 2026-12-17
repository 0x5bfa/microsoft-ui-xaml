// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

#include "Input.CharacterReceivedRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct CharacterReceivedRoutedEventArgs : CharacterReceivedRoutedEventArgsT<CharacterReceivedRoutedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        char16_t Character();
        winrt::Windows::UI::Core::CorePhysicalKeyStatus KeyStatus();
        bool Handled();
        void Handled(bool value);
        char16_t character{};
        winrt::Windows::UI::Core::CorePhysicalKeyStatus status{};
        bool handled{};
    };
}
