// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.ElasticEase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct ElasticEase : generated::ElasticEaseT<ElasticEase>
    {
        static double DefaultSpringiness();
        static int32_t DefaultOscillations();
        double curve(double t) override;
    };
}
