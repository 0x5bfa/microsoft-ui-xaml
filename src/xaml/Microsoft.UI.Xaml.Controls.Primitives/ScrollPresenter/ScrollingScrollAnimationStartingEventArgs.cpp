// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollingScrollAnimationStartingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollingScrollAnimationStartingEventArgs::ScrollingScrollAnimationStartingEventArgs(int32_t correlation, UI::Composition::CompositionAnimation const& value,
            Point from, Point to) :
            id(correlation), animation(value), start(from), end(to) {}

    int32_t ScrollingScrollAnimationStartingEventArgs::CorrelationId() { return id; }

    UI::Composition::CompositionAnimation ScrollingScrollAnimationStartingEventArgs::Animation() { return animation; }

    void ScrollingScrollAnimationStartingEventArgs::Animation(UI::Composition::CompositionAnimation const& value)
    {
            if (!value) throw hresult_invalid_argument(L"Animation cannot be set to null.");
            animation = value;
        }

    ScrollingScrollAnimationStartingEventArgs::Point ScrollingScrollAnimationStartingEventArgs::StartPosition() { return start; }

    ScrollingScrollAnimationStartingEventArgs::Point ScrollingScrollAnimationStartingEventArgs::EndPosition() { return end; }
}
