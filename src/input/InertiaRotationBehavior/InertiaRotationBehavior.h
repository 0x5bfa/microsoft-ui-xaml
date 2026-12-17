// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.InertiaRotationBehavior.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct InertiaRotationBehavior : InertiaRotationBehaviorT<InertiaRotationBehavior>
    {
        double DesiredDeceleration();
        void DesiredDeceleration(double value);
        double DesiredRotation();
        void DesiredRotation(double value);

    private:
        double deceleration{}, distance{};
    };
}
