// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Input/ManipulationStartingRoutedEventArgs/ManipulationArgs.h"
#include "Input.ManipulationCompletedRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct ManipulationCompletedRoutedEventArgs : ManipulationMotionArgs<
        ManipulationCompletedRoutedEventArgsT<ManipulationCompletedRoutedEventArgs, Xaml::implementation::RoutedEventArgs>>
    {
        bool IsInertial() { return sample.inertial; }
    };
}
