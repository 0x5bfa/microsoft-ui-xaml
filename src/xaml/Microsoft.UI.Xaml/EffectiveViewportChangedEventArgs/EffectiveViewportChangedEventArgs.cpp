// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "EffectiveViewportChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    EffectiveViewportChangedEventArgs::EffectiveViewportChangedEventArgs(Rect const& visible, Rect const& maximum, double x, double y) :
            effective(visible), largest(maximum), dx(x), dy(y) {}

    EffectiveViewportChangedEventArgs::Rect EffectiveViewportChangedEventArgs::EffectiveViewport() { return effective; }

    EffectiveViewportChangedEventArgs::Rect EffectiveViewportChangedEventArgs::MaxViewport() { return largest; }

    double EffectiveViewportChangedEventArgs::BringIntoViewDistanceX() { return dx; }

    double EffectiveViewportChangedEventArgs::BringIntoViewDistanceY() { return dy; }
}
