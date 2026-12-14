// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.FocusEngagedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct FocusEngagedEventArgs : FocusEngagedEventArgsT<FocusEngagedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        bool Handled() { return handled; }
        void Handled(bool value) { handled = value; }
        bool handled{};
    };
}
