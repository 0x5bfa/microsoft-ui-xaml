// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.EasingFunctionBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct EasingFunctionBase : generated::EasingFunctionBaseT<EasingFunctionBase>
    {
        static Animation::EasingMode DefaultEasingMode();
        double Ease(double t);
        virtual double curve(double t);
        static double exponential(double t, double rate);
        static constexpr double pi = 3.14159265358979323846;
    };
}
