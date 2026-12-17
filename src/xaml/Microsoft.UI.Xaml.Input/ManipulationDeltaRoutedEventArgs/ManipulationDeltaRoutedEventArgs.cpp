// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.ManipulationDeltaRoutedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    UI::Input::ManipulationDelta ManipulationDeltaRoutedEventArgs::Delta() { return sample.delta; }

    bool ManipulationDeltaRoutedEventArgs::IsInertial() { return sample.inertial; }

    void ManipulationDeltaRoutedEventArgs::Complete() { complete = true; }
}
