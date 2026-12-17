// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.ElasticEase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    double ElasticEase::DefaultSpringiness() { return 3; }

    int32_t ElasticEase::DefaultOscillations() { return 3; }

    double ElasticEase::curve(double t) { return exponential(t, Springiness()) * std::sin(t * pi * (2.0 * std::max(0, Oscillations()) + 0.5)); }
}
