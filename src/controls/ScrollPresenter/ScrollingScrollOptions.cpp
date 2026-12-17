// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollingScrollOptions.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollingScrollOptions::ScrollingScrollOptions(ScrollingAnimationMode mode ,
            ScrollingSnapPointsMode points ) : animation(mode), snap(points) {}

    ScrollingAnimationMode ScrollingScrollOptions::AnimationMode() { return animation; }

    void ScrollingScrollOptions::AnimationMode(ScrollingAnimationMode value) { animation = value; }

    ScrollingSnapPointsMode ScrollingScrollOptions::SnapPointsMode() { return snap; }

    void ScrollingScrollOptions::SnapPointsMode(ScrollingSnapPointsMode value) { snap = value; }
}
