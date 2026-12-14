// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.FocusDisengagedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct FocusDisengagedEventArgs : FocusDisengagedEventArgsT<FocusDisengagedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
    };
}
