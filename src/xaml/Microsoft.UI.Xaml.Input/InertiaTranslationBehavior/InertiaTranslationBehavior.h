// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.InertiaTranslationBehavior.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct InertiaTranslationBehavior : InertiaTranslationBehaviorT<InertiaTranslationBehavior>
    {
        double DesiredDeceleration();
        void DesiredDeceleration(double value);
        double DesiredDisplacement();
        void DesiredDisplacement(double value);

    private:
        double deceleration{}, distance{};
    };
}
