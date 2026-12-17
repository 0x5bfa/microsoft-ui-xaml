// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ExceptionRoutedEventArgs.g.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ExceptionRoutedEventArgs : ExceptionRoutedEventArgsT<ExceptionRoutedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        ExceptionRoutedEventArgs() = default;
        explicit ExceptionRoutedEventArgs(hstring const& value);
        hstring ErrorMessage() const;
        hstring message;
    };
}
