// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.FadeOutThemeAnimation.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct FadeOutThemeAnimation : generated::FadeOutThemeAnimationT<FadeOutThemeAnimation>
    {
        double natural() override { return 0.167; }
    };
}
