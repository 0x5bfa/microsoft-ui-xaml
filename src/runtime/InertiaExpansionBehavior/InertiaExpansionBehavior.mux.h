// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.InertiaExpansionBehavior.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct InertiaExpansionBehavior : InertiaExpansionBehaviorT<InertiaExpansionBehavior>
    {
        double DesiredDeceleration() { return deceleration; }
        void DesiredDeceleration(double value) { deceleration = value; }
        double DesiredExpansion() { return distance; }
        void DesiredExpansion(double value) { distance = value; }

    private:
        double deceleration{}, distance{};
    };
}
