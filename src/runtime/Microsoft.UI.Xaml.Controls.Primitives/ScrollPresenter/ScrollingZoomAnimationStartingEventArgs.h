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
            Point pivot, float from, float to) :
            id(correlation), animation(value), center(pivot), start(from), end(to) {}

        int32_t CorrelationId() { return id; }
        UI::Composition::CompositionAnimation Animation() { return animation; }
        void Animation(UI::Composition::CompositionAnimation const& value)
        {
            if (!value) throw hresult_invalid_argument(L"Animation cannot be set to null.");
            animation = value;
        }
        Point CenterPoint() { return center; }
        float StartZoomFactor() { return start; }
        float EndZoomFactor() { return end; }

    private:
        int32_t id;
        UI::Composition::CompositionAnimation animation;
        Point center;
        float start, end;
    };
}
