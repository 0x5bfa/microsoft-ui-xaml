// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.EasingFunctionBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct EasingFunctionBase : generated::EasingFunctionBaseT<EasingFunctionBase>
    {
        static Animation::EasingMode DefaultEasingMode() { return Animation::EasingMode::EaseOut; }
        double Ease(double t)
        {
            switch (EasingMode())
            {
            case Animation::EasingMode::EaseIn: return curve(t);
            case Animation::EasingMode::EaseOut: return 1 - curve(1 - t);
            case Animation::EasingMode::EaseInOut: return t < .5 ? curve(2 * t) / 2 : 1 - curve(2 - 2 * t) / 2;
            default: throw hresult_invalid_argument();
            }
        }
        virtual double curve(double t) { return t; }
        static double exponential(double t, double rate)
        {
            if (std::abs(rate) < 1e-7) return t;
            return std::expm1(rate * t) / std::expm1(rate);
        }
        static constexpr double pi = 3.14159265358979323846;
    };
}
