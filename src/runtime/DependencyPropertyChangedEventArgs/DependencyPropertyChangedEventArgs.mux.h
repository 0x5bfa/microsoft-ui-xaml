// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DependencyPropertyChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DependencyPropertyChangedEventArgs : DependencyPropertyChangedEventArgsT<DependencyPropertyChangedEventArgs>
    {
        using Value = mux::runtime::Object;
        DependencyPropertyChangedEventArgs(Xaml::DependencyProperty const& dp, Value const& old, Value const& next) :
            dp(dp), old(old), next(next) {}
        Xaml::DependencyProperty Property() { return dp; }
        Value OldValue() { return old; }
        Value NewValue() { return next; }
        Xaml::DependencyProperty dp;
        Value old, next;
    };
}
