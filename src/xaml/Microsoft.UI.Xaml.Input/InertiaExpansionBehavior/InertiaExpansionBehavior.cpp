// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.InertiaExpansionBehavior.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    double InertiaExpansionBehavior::DesiredDeceleration() { return deceleration; }

    void InertiaExpansionBehavior::DesiredDeceleration(double value) { deceleration = value; }

    double InertiaExpansionBehavior::DesiredExpansion() { return distance; }

    void InertiaExpansionBehavior::DesiredExpansion(double value) { distance = value; }
}
