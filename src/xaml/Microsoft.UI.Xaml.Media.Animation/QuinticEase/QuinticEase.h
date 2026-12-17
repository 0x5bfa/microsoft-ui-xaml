// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.QuinticEase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct QuinticEase : generated::QuinticEaseT<QuinticEase>
    {
        double curve(double t) override { return t * t * t * t * t; }
    };
}
