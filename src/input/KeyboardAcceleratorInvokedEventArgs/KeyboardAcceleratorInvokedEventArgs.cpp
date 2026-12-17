// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.KeyboardAcceleratorInvokedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    KeyboardAcceleratorInvokedEventArgs::KeyboardAcceleratorInvokedEventArgs(Xaml::DependencyObject const& element, Input::KeyboardAccelerator const& accelerator)
    {
            m_element.set(element);
            m_accelerator.set(accelerator);
        }

    bool KeyboardAcceleratorInvokedEventArgs::Handled() { return m_handled; }

    void KeyboardAcceleratorInvokedEventArgs::Handled(bool value) { m_handled = value; }

    Xaml::DependencyObject KeyboardAcceleratorInvokedEventArgs::Element() { return m_element.get(); }

    Input::KeyboardAccelerator KeyboardAcceleratorInvokedEventArgs::KeyboardAccelerator() { return m_accelerator.get(); }
}
