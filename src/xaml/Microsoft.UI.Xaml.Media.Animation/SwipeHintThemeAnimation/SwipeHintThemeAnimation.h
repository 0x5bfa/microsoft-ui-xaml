// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.SwipeHintThemeAnimation.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct SwipeHintThemeAnimation : generated::SwipeHintThemeAnimationT<SwipeHintThemeAnimation>
    {
        double natural() override { return 0.333; }
    };
}
