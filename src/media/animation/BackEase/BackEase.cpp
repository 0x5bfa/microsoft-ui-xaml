// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.BackEase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    double BackEase::DefaultAmplitude() { return 1; }

    double BackEase::curve(double t) { return t * t * t - Amplitude() * t * std::sin(pi * t); }
}
