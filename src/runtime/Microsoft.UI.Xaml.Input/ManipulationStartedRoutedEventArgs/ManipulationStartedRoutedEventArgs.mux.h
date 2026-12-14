// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Input/ManipulationStartingRoutedEventArgs/ManipulationArgs.h"
#include "Input.ManipulationStartedRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct ManipulationStartedRoutedEventArgs : ManipulationMotionArgs<
        ManipulationStartedRoutedEventArgsT<ManipulationStartedRoutedEventArgs, Xaml::implementation::RoutedEventArgs>>
    {
        void Complete() { complete = true; }
        bool complete{};
    };
}
