// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.BackEase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct BackEase : generated::BackEaseT<BackEase>
    {
        static double DefaultAmplitude() { return 1; }
        double curve(double t) override { return t * t * t - Amplitude() * t * std::sin(pi * t); }
    };
}
