// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Input/ManipulationStartingRoutedEventArgs/ManipulationArgs.h"
#include "Input.ManipulationDeltaRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct ManipulationDeltaRoutedEventArgs : ManipulationMotionArgs<
        ManipulationDeltaRoutedEventArgsT<ManipulationDeltaRoutedEventArgs, Xaml::implementation::RoutedEventArgs>>
    {
        UI::Input::ManipulationDelta Delta();
        bool IsInertial();
        void Complete();
        bool complete{};
    };
}
