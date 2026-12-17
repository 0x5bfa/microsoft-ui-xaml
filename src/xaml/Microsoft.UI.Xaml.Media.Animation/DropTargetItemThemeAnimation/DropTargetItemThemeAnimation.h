// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Media.Animation.DropTargetItemThemeAnimation.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Media::Animation::implementation
{
    struct DropTargetItemThemeAnimation : generated::DropTargetItemThemeAnimationT<DropTargetItemThemeAnimation>
    {
        double natural() override { return 0.2; }
    };
}
