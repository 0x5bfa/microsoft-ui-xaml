// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.CanExecuteRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    bool CanExecuteRequestedEventArgs::CanExecute() { return m_canExecute; }

    void CanExecuteRequestedEventArgs::CanExecute(bool value) { m_canExecute = value; }
}
