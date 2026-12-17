// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.CircleEase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    double CircleEase::curve(double t) { return 1 - std::sqrt(std::max(0., 1 - t * t)); }
}
