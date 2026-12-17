// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.ManipulationStartingRoutedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    void ManipulationStartingRoutedEventArgs::Container(Xaml::UIElement const& value) { container.set(value); }

    Input::ManipulationModes ManipulationStartingRoutedEventArgs::Mode() { return mode; }

    void ManipulationStartingRoutedEventArgs::Mode(Input::ManipulationModes const& value) { mode = value; }

    Input::ManipulationPivot ManipulationStartingRoutedEventArgs::Pivot() { return pivot.get(); }

    void ManipulationStartingRoutedEventArgs::Pivot(Input::ManipulationPivot const& value) { pivot.set(value); }
}
