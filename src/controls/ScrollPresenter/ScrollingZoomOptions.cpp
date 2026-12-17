// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollingZoomOptions.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollingZoomOptions::ScrollingZoomOptions(ScrollingAnimationMode mode ,
            ScrollingSnapPointsMode points ) : animation(mode), snap(points) {}

    ScrollingAnimationMode ScrollingZoomOptions::AnimationMode() { return animation; }

    void ScrollingZoomOptions::AnimationMode(ScrollingAnimationMode value) { animation = value; }

    ScrollingSnapPointsMode ScrollingZoomOptions::SnapPointsMode() { return snap; }

    void ScrollingZoomOptions::SnapPointsMode(ScrollingSnapPointsMode value) { snap = value; }
}
