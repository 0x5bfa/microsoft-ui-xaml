// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DependencyPropertyChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    DependencyPropertyChangedEventArgs::DependencyPropertyChangedEventArgs(Xaml::DependencyProperty const& dp, Value const& old, Value const& next) :
            dp(dp), old(old), next(next) {}

    Xaml::DependencyProperty DependencyPropertyChangedEventArgs::Property() { return dp; }

    DependencyPropertyChangedEventArgs::Value DependencyPropertyChangedEventArgs::OldValue() { return old; }

    DependencyPropertyChangedEventArgs::Value DependencyPropertyChangedEventArgs::NewValue() { return next; }
}
