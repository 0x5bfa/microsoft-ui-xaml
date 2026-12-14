// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DataContextChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DataContextChangedEventArgs : DataContextChangedEventArgsT<DataContextChangedEventArgs>
    {
        explicit DataContextChangedEventArgs(IInspectable const& value) : value(value) {}
        IInspectable NewValue() { return value; }
        bool Handled() { return handled; }
        void Handled(bool v) { handled = v; }
        IInspectable value;
        bool handled{};
    };
}
