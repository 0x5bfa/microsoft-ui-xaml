// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollingScrollOptions.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollingScrollOptions : ScrollingScrollOptionsT<ScrollingScrollOptions>
    {
        explicit ScrollingScrollOptions(ScrollingAnimationMode mode = ScrollingAnimationMode::Auto,
            ScrollingSnapPointsMode points = ScrollingSnapPointsMode::Default) : animation(mode), snap(points) {}

        ScrollingAnimationMode AnimationMode() { return animation; }
        void AnimationMode(ScrollingAnimationMode value) { animation = value; }
        ScrollingSnapPointsMode SnapPointsMode() { return snap; }
        void SnapPointsMode(ScrollingSnapPointsMode value) { snap = value; }

    private:
        ScrollingAnimationMode animation;
        ScrollingSnapPointsMode snap;
    };
}
