// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Input/TappedRoutedEventArgs/GestureArgs.h"

#include "Input.TappedRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct TappedRoutedEventArgs : GestureArgs<TappedRoutedEventArgsT<TappedRoutedEventArgs, Xaml::implementation::RoutedEventArgs>>
    {
    };
}
