// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "media/animation/ConnectedAnimationConfiguration/ConnectedAnimationConfiguration.h"

#include "Media.Animation.DirectConnectedAnimationConfiguration.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct DirectConnectedAnimationConfiguration : DirectConnectedAnimationConfigurationT<DirectConnectedAnimationConfiguration, ConnectedAnimationConfiguration>
    {
    };
}
