// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.SineEase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct SineEase : generated::SineEaseT<SineEase>
    {
        double curve(double t) override { return 1 - std::cos(t * pi / 2); }
    };
}
