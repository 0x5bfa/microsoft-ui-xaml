// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ExceptionRoutedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ExceptionRoutedEventArgs : ExceptionRoutedEventArgsT<ExceptionRoutedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        ExceptionRoutedEventArgs() = default;
        explicit ExceptionRoutedEventArgs(hstring const& value) : message(value) {}
        hstring ErrorMessage() const { return message; }
        hstring message;
    };
}
