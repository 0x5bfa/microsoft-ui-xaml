// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DependencyPropertyChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DependencyPropertyChangedEventArgs : DependencyPropertyChangedEventArgsT<DependencyPropertyChangedEventArgs>
    {
        using Value = mux::runtime::Object;
        DependencyPropertyChangedEventArgs(Xaml::DependencyProperty const& dp, Value const& old, Value const& next);
        Xaml::DependencyProperty Property();
        Value OldValue();
        Value NewValue();
        Xaml::DependencyProperty dp;
        Value old, next;
    };
}
