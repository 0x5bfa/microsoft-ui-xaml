// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "XamlResourceReferenceFailedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    XamlResourceReferenceFailedEventArgs::XamlResourceReferenceFailedEventArgs(hstring const& message) : m_message(message) {}

    hstring XamlResourceReferenceFailedEventArgs::Message() const { return m_message; }
}
