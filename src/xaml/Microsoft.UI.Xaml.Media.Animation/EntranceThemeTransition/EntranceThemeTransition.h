// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.EntranceThemeTransition.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct EntranceThemeTransition : generated::EntranceThemeTransitionT<EntranceThemeTransition>
    {
        static double DefaultFromHorizontalOffset() { return 40; }
        static bool DefaultIsStaggeringEnabled() { return true; }
    };
}
