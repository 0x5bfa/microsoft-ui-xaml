// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.HoldingRoutedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml.Input/TappedRoutedEventArgs/GestureArgs.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct HoldingRoutedEventArgs : GestureArgs<HoldingRoutedEventArgsT<HoldingRoutedEventArgs, Xaml::implementation::RoutedEventArgs>>
    {
        UI::Input::HoldingState HoldingState() { return state; }
        UI::Input::HoldingState state{};
    };
}
