// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.FadeInThemeAnimation.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct FadeInThemeAnimation : generated::FadeInThemeAnimationT<FadeInThemeAnimation>
    {
        double natural() override { return 0.25; }
    };
}
