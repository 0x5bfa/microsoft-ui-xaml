// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.PropertyChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct PropertyChangedEventArgs : PropertyChangedEventArgsT<PropertyChangedEventArgs>
    {
        explicit PropertyChangedEventArgs(hstring const& name) : name(name) {}
        hstring PropertyName() { return name; }
        hstring name;
    };
}
