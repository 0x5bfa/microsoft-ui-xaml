// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.DrillInThemeAnimation.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct DrillInThemeAnimation : generated::DrillInThemeAnimationT<DrillInThemeAnimation>
    {
        double natural() override { return 0.333; }
    };
}
