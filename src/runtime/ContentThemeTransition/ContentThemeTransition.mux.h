// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.ContentThemeTransition.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct ContentThemeTransition : generated::ContentThemeTransitionT<ContentThemeTransition>
    {
        static double DefaultHorizontalOffset() { return 40; }
    };
}
