// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.ProcessKeyboardAcceleratorEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    ProcessKeyboardAcceleratorEventArgs::ProcessKeyboardAcceleratorEventArgs(winrt::Windows::System::VirtualKey key,
            winrt::Windows::System::VirtualKeyModifiers modifiers) : m_key(key), m_modifiers(modifiers) {}

    winrt::Windows::System::VirtualKey ProcessKeyboardAcceleratorEventArgs::Key() { return m_key; }

    winrt::Windows::System::VirtualKeyModifiers ProcessKeyboardAcceleratorEventArgs::Modifiers() { return m_modifiers; }

    bool ProcessKeyboardAcceleratorEventArgs::Handled() { return m_handled; }

    void ProcessKeyboardAcceleratorEventArgs::Handled(bool value) { m_handled = value; }
}
