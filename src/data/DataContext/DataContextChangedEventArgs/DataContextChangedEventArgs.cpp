// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DataContextChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    DataContextChangedEventArgs::DataContextChangedEventArgs(IInspectable const& value) : value(value) {}

    winrt::Windows::Foundation::IInspectable DataContextChangedEventArgs::NewValue() { return value; }

    bool DataContextChangedEventArgs::Handled() { return handled; }

    void DataContextChangedEventArgs::Handled(bool v) { handled = v; }
}
