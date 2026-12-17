// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.ConnectedAnimationConfiguration.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    // The public base has no factory of its own, but its derived classes
    // accept an outer identity and use this root's C++/WinRT storage.
    struct ConnectedAnimationConfiguration : ConnectedAnimationConfigurationT<ConnectedAnimationConfiguration, winrt::composable>
    {
    };
}
