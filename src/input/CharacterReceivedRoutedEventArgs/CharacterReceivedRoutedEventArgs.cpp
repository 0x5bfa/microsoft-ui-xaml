// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.CharacterReceivedRoutedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    char16_t CharacterReceivedRoutedEventArgs::Character() { return character; }

    winrt::Windows::UI::Core::CorePhysicalKeyStatus CharacterReceivedRoutedEventArgs::KeyStatus() { return status; }

    bool CharacterReceivedRoutedEventArgs::Handled() { return handled; }

    void CharacterReceivedRoutedEventArgs::Handled(bool value) { handled = value; }
}
