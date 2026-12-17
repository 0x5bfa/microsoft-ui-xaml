// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.ManipulationCompletedRoutedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    bool ManipulationCompletedRoutedEventArgs::IsInertial() { return sample.inertial; }
}
