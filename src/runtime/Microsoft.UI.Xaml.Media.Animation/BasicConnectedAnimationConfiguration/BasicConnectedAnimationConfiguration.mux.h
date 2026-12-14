// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Media.Animation/ConnectedAnimationConfiguration/ConnectedAnimationConfiguration.mux.h"

#include "Media.Animation.BasicConnectedAnimationConfiguration.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct BasicConnectedAnimationConfiguration : BasicConnectedAnimationConfigurationT<BasicConnectedAnimationConfiguration, ConnectedAnimationConfiguration>
    {
    };
}
