// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.FocusEngagedEventArgs.g.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct FocusEngagedEventArgs : FocusEngagedEventArgsT<FocusEngagedEventArgs, Xaml::implementation::RoutedEventArgs>
    {
        bool Handled();
        void Handled(bool value);
        bool handled{};
    };
}
