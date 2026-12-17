// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DataContextChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DataContextChangedEventArgs : DataContextChangedEventArgsT<DataContextChangedEventArgs>
    {
        explicit DataContextChangedEventArgs(IInspectable const& value);
        IInspectable NewValue();
        bool Handled();
        void Handled(bool v);
        IInspectable value;
        bool handled{};
    };
}
