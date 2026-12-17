// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "UnhandledExceptionEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    UnhandledExceptionEventArgs::UnhandledExceptionEventArgs(hresult code, hstring const& message) : m_code(code), m_message(message) {}

    hresult UnhandledExceptionEventArgs::Exception() const { return m_code; }

    hstring UnhandledExceptionEventArgs::Message() const { return m_message; }

    bool UnhandledExceptionEventArgs::Handled() const { return m_handled; }

    void UnhandledExceptionEventArgs::Handled(bool value) { m_handled = value; }
}
