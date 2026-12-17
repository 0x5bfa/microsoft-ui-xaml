// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Media.Animation.GravityConnectedAnimationConfiguration.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    bool GravityConnectedAnimationConfiguration::IsShadowEnabled() { return shadow; }

    void GravityConnectedAnimationConfiguration::IsShadowEnabled(bool value) { shadow = value; }
}
