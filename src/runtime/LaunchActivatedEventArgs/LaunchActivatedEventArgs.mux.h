// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "LaunchActivatedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct LaunchActivatedEventArgs : LaunchActivatedEventArgsT<LaunchActivatedEventArgs>
    {
        hstring Arguments() { return {}; }
        winrt::Windows::ApplicationModel::Activation::LaunchActivatedEventArgs UWPLaunchActivatedEventArgs() { return nullptr; }
    };
}
