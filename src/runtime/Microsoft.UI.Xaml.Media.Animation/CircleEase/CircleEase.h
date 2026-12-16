// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.CircleEase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct CircleEase : generated::CircleEaseT<CircleEase>
    {
        double curve(double t) override { return 1 - std::sqrt(std::max(0., 1 - t * t)); }
    };
}
