// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.InertiaTranslationBehavior.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct InertiaTranslationBehavior : InertiaTranslationBehaviorT<InertiaTranslationBehavior>
    {
        double DesiredDeceleration() { return deceleration; }
        void DesiredDeceleration(double value) { deceleration = value; }
        double DesiredDisplacement() { return distance; }
        void DesiredDisplacement(double value) { distance = value; }

    private:
        double deceleration{}, distance{};
    };
}
