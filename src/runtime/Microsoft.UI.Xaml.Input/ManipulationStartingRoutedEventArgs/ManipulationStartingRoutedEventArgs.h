// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Input/ManipulationStartingRoutedEventArgs/ManipulationArgs.h"
#include "Input.ManipulationStartingRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct ManipulationStartingRoutedEventArgs : ManipulationArgs<
        ManipulationStartingRoutedEventArgsT<ManipulationStartingRoutedEventArgs, Xaml::implementation::RoutedEventArgs>>
    {
        using ManipulationArgs::Container;
        void Container(Xaml::UIElement const& value) { container.set(value); }
        Input::ManipulationModes Mode() { return mode; }
        void Mode(Input::ManipulationModes const& value) { mode = value; }
        Input::ManipulationPivot Pivot() { return pivot.get(); }
        void Pivot(Input::ManipulationPivot const& value) { pivot.set(value); }

    private:
        Input::ManipulationModes mode{};
        mux::runtime::tracker_ref<Input::ManipulationPivot> pivot{ tracking };
    };
}
