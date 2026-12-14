// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.ProcessKeyboardAcceleratorEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct ProcessKeyboardAcceleratorEventArgs : ProcessKeyboardAcceleratorEventArgsT<ProcessKeyboardAcceleratorEventArgs>
    {
        ProcessKeyboardAcceleratorEventArgs(winrt::Windows::System::VirtualKey key,
            winrt::Windows::System::VirtualKeyModifiers modifiers) : m_key(key), m_modifiers(modifiers) {}

        winrt::Windows::System::VirtualKey Key() { return m_key; }
        winrt::Windows::System::VirtualKeyModifiers Modifiers() { return m_modifiers; }
        bool Handled() { return m_handled; }
        void Handled(bool value) { m_handled = value; }
        bool handledShouldNotImpedeTextInput{};

    private:
        winrt::Windows::System::VirtualKey m_key;
        winrt::Windows::System::VirtualKeyModifiers m_modifiers;
        bool m_handled{};
    };
}
