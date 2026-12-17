// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.LosingFocusEventArgs.g.h"
#include "api/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"
#include "api/Microsoft.UI.Xaml.Input/FocusManager/FocusRequest.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct LosingFocusEventArgs : FocusRequest<LosingFocusEventArgsT<LosingFocusEventArgs, Xaml::implementation::RoutedEventArgs>>
    {
    };
}
