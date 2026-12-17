// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Data.PropertyChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    PropertyChangedEventArgs::PropertyChangedEventArgs(hstring const& name) : name(name) {}

    hstring PropertyChangedEventArgs::PropertyName() { return name; }
}
