// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.NoFocusCandidateFoundEventArgs.g.h"
#include "framework/RoutedEvent/RoutedEventArgs/RoutedEventArgs.h"
#include "input/FocusManager/FocusRequest.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct NoFocusCandidateFoundEventArgs : FocusRoute<NoFocusCandidateFoundEventArgsT<NoFocusCandidateFoundEventArgs, Xaml::implementation::RoutedEventArgs>>
    {
    };
}
