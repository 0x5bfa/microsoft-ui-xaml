// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollingZoomAnimationStartingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollingZoomAnimationStartingEventArgs::ScrollingZoomAnimationStartingEventArgs(int32_t correlation, UI::Composition::CompositionAnimation const& value,
            Point pivot, float from, float to) :
            id(correlation), animation(value), center(pivot), start(from), end(to) {}

    int32_t ScrollingZoomAnimationStartingEventArgs::CorrelationId() { return id; }

    UI::Composition::CompositionAnimation ScrollingZoomAnimationStartingEventArgs::Animation() { return animation; }

    void ScrollingZoomAnimationStartingEventArgs::Animation(UI::Composition::CompositionAnimation const& value)
    {
            if (!value) throw hresult_invalid_argument(L"Animation cannot be set to null.");
            animation = value;
        }

    ScrollingZoomAnimationStartingEventArgs::Point ScrollingZoomAnimationStartingEventArgs::CenterPoint() { return center; }

    float ScrollingZoomAnimationStartingEventArgs::StartZoomFactor() { return start; }

    float ScrollingZoomAnimationStartingEventArgs::EndZoomFactor() { return end; }
}
