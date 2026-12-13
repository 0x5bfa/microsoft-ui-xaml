// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.BounceEase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct BounceEase : generated::BounceEaseT<BounceEase>
    {
        static int32_t DefaultBounces() { return 3; }
        static double DefaultBounciness() { return 2; }
        double curve(double t) override
        {
            double count = std::max(0, Bounces());
            double ratio = Bounciness();
            if (ratio <= 1 + 1e-7) ratio = 1.01;
            // Successive parabolas grow geometrically. The last ends at its peak.
            double last = std::pow(ratio, count);
            double x = t * ((last - 1) / (ratio - 1) + last / 2);
            double index = std::floor(std::log1p(x * (ratio - 1)) / std::log(ratio));
            double width = std::pow(ratio, index);
            double u = (x - (width - 1) / (ratio - 1)) / width;
            return 4 * u * (1 - u) * width / last;
        }
    };
}
