// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TextChangedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TextChangedEventArgs : TextChangedEventArgsT<TextChangedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        explicit TextChangedEventArgs(mux::runtime::Object const& sender) { original.set(sender); }
    };
}
