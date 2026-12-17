// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollingZoomOptions.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollingZoomOptions : ScrollingZoomOptionsT<ScrollingZoomOptions>
    {
        explicit ScrollingZoomOptions(ScrollingAnimationMode mode = ScrollingAnimationMode::Auto,
            ScrollingSnapPointsMode points = ScrollingSnapPointsMode::Default);

        ScrollingAnimationMode AnimationMode();
        void AnimationMode(ScrollingAnimationMode value);
        ScrollingSnapPointsMode SnapPointsMode();
        void SnapPointsMode(ScrollingSnapPointsMode value);

    private:
        ScrollingAnimationMode animation;
        ScrollingSnapPointsMode snap;
    };
}
