// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.EasingFunctionBase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    Animation::EasingMode EasingFunctionBase::DefaultEasingMode() { return Animation::EasingMode::EaseOut; }

    double EasingFunctionBase::Ease(double t)
    {
            switch (EasingMode())
            {
            case Animation::EasingMode::EaseIn: return curve(t);
            case Animation::EasingMode::EaseOut: return 1 - curve(1 - t);
            case Animation::EasingMode::EaseInOut: return t < .5 ? curve(2 * t) / 2 : 1 - curve(2 - 2 * t) / 2;
            default: throw hresult_invalid_argument();
            }
        }

    double EasingFunctionBase::curve(double t) { return t; }

    double EasingFunctionBase::exponential(double t, double rate)
    {
            if (std::abs(rate) < 1e-7) return t;
            return std::expm1(rate * t) / std::expm1(rate);
        }
}
