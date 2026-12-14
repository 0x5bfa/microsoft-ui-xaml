// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"
#include "Controls.Primitives.ScrollEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ScrollEventArgs : ScrollEventArgsT<ScrollEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        ScrollEventArgs() = default;
        ScrollEventArgs(Primitives::ScrollEventType kind, double position) : type(kind), value(position) {}
        double NewValue() { return value; }
        Primitives::ScrollEventType ScrollEventType() { return type; }

    private:
        Primitives::ScrollEventType type{};
        double value{};
    };
}
