// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollingZoomAnimationStartingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollingZoomAnimationStartingEventArgs : ScrollingZoomAnimationStartingEventArgsT<ScrollingZoomAnimationStartingEventArgs>
    {
        using Point = winrt::Windows::Foundation::Numerics::float2;
        ScrollingZoomAnimationStartingEventArgs(int32_t correlation, UI::Composition::CompositionAnimation const& value,
            Point pivot, float from, float to);

        int32_t CorrelationId();
        UI::Composition::CompositionAnimation Animation();
        void Animation(UI::Composition::CompositionAnimation const& value);
        Point CenterPoint();
        float StartZoomFactor();
        float EndZoomFactor();

    private:
        int32_t id;
        UI::Composition::CompositionAnimation animation;
        Point center;
        float start, end;
    };
}
