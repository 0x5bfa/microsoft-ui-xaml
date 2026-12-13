// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.QuarticEase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct QuarticEase : generated::QuarticEaseT<QuarticEase>
    {
        double curve(double t) override { return t * t * t * t; }
    };
}
