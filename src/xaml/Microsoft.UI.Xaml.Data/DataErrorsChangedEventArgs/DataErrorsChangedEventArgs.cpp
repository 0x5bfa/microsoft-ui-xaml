// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Data.DataErrorsChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    DataErrorsChangedEventArgs::DataErrorsChangedEventArgs(hstring const& value) : name(value) {}

    hstring DataErrorsChangedEventArgs::PropertyName() const { return name; }

    void DataErrorsChangedEventArgs::PropertyName(hstring const& value) { name = value; }
}
