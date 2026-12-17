// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.ManipulationInertiaStartingRoutedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    UI::Input::ManipulationDelta ManipulationInertiaStartingRoutedEventArgs::Delta() { return sample.delta; }

    Input::InertiaExpansionBehavior ManipulationInertiaStartingRoutedEventArgs::ExpansionBehavior() { return expansion.get(); }

    void ManipulationInertiaStartingRoutedEventArgs::ExpansionBehavior(Input::InertiaExpansionBehavior const& value) { expansion.set(value); }

    Input::InertiaRotationBehavior ManipulationInertiaStartingRoutedEventArgs::RotationBehavior() { return rotation.get(); }

    void ManipulationInertiaStartingRoutedEventArgs::RotationBehavior(Input::InertiaRotationBehavior const& value) { rotation.set(value); }

    Input::InertiaTranslationBehavior ManipulationInertiaStartingRoutedEventArgs::TranslationBehavior() { return translation.get(); }

    void ManipulationInertiaStartingRoutedEventArgs::TranslationBehavior(Input::InertiaTranslationBehavior const& value) { translation.set(value); }
}
