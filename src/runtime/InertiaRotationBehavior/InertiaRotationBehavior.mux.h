// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.InertiaRotationBehavior.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct InertiaRotationBehavior : InertiaRotationBehaviorT<InertiaRotationBehavior>
    {
        double DesiredDeceleration() { return deceleration; }
        void DesiredDeceleration(double value) { deceleration = value; }
        double DesiredRotation() { return distance; }
        void DesiredRotation(double value) { distance = value; }

    private:
        double deceleration{}, distance{};
    };
}
