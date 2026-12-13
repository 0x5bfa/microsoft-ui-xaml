// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.PopupThemeTransition.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct PopupThemeTransition : generated::PopupThemeTransitionT<PopupThemeTransition>
    {
        static double DefaultFromVerticalOffset() { return 40; }
    };
}
