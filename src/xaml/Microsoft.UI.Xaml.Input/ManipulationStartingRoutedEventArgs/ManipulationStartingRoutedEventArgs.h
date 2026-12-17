// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml.Input/ManipulationStartingRoutedEventArgs/ManipulationArgs.h"
#include "Input.ManipulationStartingRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct ManipulationStartingRoutedEventArgs : ManipulationArgs<
        ManipulationStartingRoutedEventArgsT<ManipulationStartingRoutedEventArgs, Xaml::implementation::RoutedEventArgs>>
    {
        using ManipulationArgs::Container;
        void Container(Xaml::UIElement const& value);
        Input::ManipulationModes Mode();
        void Mode(Input::ManipulationModes const& value);
        Input::ManipulationPivot Pivot();
        void Pivot(Input::ManipulationPivot const& value);

    private:
        Input::ManipulationModes mode{};
        mux::runtime::tracker_ref<Input::ManipulationPivot> pivot{ tracking };
    };
}
