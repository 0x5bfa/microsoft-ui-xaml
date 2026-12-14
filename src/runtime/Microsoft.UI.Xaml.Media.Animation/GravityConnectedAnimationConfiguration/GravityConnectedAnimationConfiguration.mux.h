// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Media.Animation/ConnectedAnimationConfiguration/ConnectedAnimationConfiguration.mux.h"

#include "Media.Animation.GravityConnectedAnimationConfiguration.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct GravityConnectedAnimationConfiguration : GravityConnectedAnimationConfigurationT<GravityConnectedAnimationConfiguration, ConnectedAnimationConfiguration>
    {
        bool IsShadowEnabled() { return shadow; }
        void IsShadowEnabled(bool value) { shadow = value; }
        bool shadow{ true };
    };
}
