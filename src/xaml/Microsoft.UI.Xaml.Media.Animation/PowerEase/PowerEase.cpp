// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.PowerEase.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    double PowerEase::DefaultPower() { return 2; }

    double PowerEase::curve(double t) { return std::pow(t, std::max(0., Power())); }
}
