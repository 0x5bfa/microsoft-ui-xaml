// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.PowerEase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct PowerEase : generated::PowerEaseT<PowerEase>
    {
        static double DefaultPower();
        double curve(double t) override;
    };
}
