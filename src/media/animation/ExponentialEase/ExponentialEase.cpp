// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.ExponentialEase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    double ExponentialEase::DefaultExponent() { return 2; }

    double ExponentialEase::curve(double t) { return exponential(t, Exponent()); }
}
