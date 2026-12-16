// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollingScrollAnimationStartingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollingScrollAnimationStartingEventArgs : ScrollingScrollAnimationStartingEventArgsT<ScrollingScrollAnimationStartingEventArgs>
    {
        using Point = winrt::Windows::Foundation::Numerics::float2;
        ScrollingScrollAnimationStartingEventArgs(int32_t correlation, UI::Composition::CompositionAnimation const& value,
            Point from, Point to) :
            id(correlation), animation(value), start(from), end(to) {}

        int32_t CorrelationId() { return id; }
        UI::Composition::CompositionAnimation Animation() { return animation; }
        void Animation(UI::Composition::CompositionAnimation const& value)
        {
            if (!value) throw hresult_invalid_argument(L"Animation cannot be set to null.");
            animation = value;
        }
        Point StartPosition() { return start; }
        Point EndPosition() { return end; }

    private:
        int32_t id;
        UI::Composition::CompositionAnimation animation;
        Point start, end;
    };
}
