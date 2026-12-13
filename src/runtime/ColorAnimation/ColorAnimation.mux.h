// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.ColorAnimation.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct ColorAnimation : generated::ColorAnimationT<ColorAnimation>
    {
        Object sample(double, double progress, Object const& base) override;
    };
}
