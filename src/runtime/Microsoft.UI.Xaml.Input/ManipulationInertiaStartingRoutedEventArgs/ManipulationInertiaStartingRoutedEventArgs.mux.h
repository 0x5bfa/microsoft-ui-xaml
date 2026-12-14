// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Input/ManipulationStartingRoutedEventArgs/ManipulationArgs.h"
#include "Input.ManipulationInertiaStartingRoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct ManipulationInertiaStartingRoutedEventArgs : ManipulationMotionArgs<
        ManipulationInertiaStartingRoutedEventArgsT<ManipulationInertiaStartingRoutedEventArgs, Xaml::implementation::RoutedEventArgs>>
    {
        UI::Input::ManipulationDelta Delta() { return sample.delta; }
        Input::InertiaExpansionBehavior ExpansionBehavior() { return expansion.get(); }
        void ExpansionBehavior(Input::InertiaExpansionBehavior const& value) { expansion.set(value); }
        Input::InertiaRotationBehavior RotationBehavior() { return rotation.get(); }
        void RotationBehavior(Input::InertiaRotationBehavior const& value) { rotation.set(value); }
        Input::InertiaTranslationBehavior TranslationBehavior() { return translation.get(); }
        void TranslationBehavior(Input::InertiaTranslationBehavior const& value) { translation.set(value); }

    private:
        mux::runtime::tracker_ref<Input::InertiaExpansionBehavior> expansion{ tracking };
        mux::runtime::tracker_ref<Input::InertiaRotationBehavior> rotation{ tracking };
        mux::runtime::tracker_ref<Input::InertiaTranslationBehavior> translation{ tracking };
    };
}
