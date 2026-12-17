// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "ExceptionRoutedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    ExceptionRoutedEventArgs::ExceptionRoutedEventArgs(hstring const& value) : message(value) {}

    hstring ExceptionRoutedEventArgs::ErrorMessage() const { return message; }
}
