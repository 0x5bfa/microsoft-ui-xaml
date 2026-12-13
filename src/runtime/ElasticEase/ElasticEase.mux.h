// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.ElasticEase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct ElasticEase : generated::ElasticEaseT<ElasticEase>
    {
        static double DefaultSpringiness() { return 3; }
        static int32_t DefaultOscillations() { return 3; }
        double curve(double t) override { return exponential(t, Springiness()) * std::sin(t * pi * (2.0 * std::max(0, Oscillations()) + 0.5)); }
    };
}
