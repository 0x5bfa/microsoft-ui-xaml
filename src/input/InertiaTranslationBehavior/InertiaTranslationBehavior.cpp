// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.InertiaTranslationBehavior.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    double InertiaTranslationBehavior::DesiredDeceleration() { return deceleration; }

    void InertiaTranslationBehavior::DesiredDeceleration(double value) { deceleration = value; }

    double InertiaTranslationBehavior::DesiredDisplacement() { return distance; }

    void InertiaTranslationBehavior::DesiredDisplacement(double value) { distance = value; }
}
