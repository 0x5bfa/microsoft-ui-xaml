// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Input.InertiaRotationBehavior.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    double InertiaRotationBehavior::DesiredDeceleration() { return deceleration; }

    void InertiaRotationBehavior::DesiredDeceleration(double value) { deceleration = value; }

    double InertiaRotationBehavior::DesiredRotation() { return distance; }

    void InertiaRotationBehavior::DesiredRotation(double value) { distance = value; }
}
