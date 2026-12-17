// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "BindingFailedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    BindingFailedEventArgs::BindingFailedEventArgs(hstring const& message) : m_message(message) {}

    hstring BindingFailedEventArgs::Message() const { return m_message; }
}
