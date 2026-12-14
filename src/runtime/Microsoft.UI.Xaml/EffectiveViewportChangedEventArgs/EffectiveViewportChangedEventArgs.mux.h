// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectiveViewportChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct EffectiveViewportChangedEventArgs : EffectiveViewportChangedEventArgsT<EffectiveViewportChangedEventArgs>
    {
        using Rect = winrt::Windows::Foundation::Rect;
        EffectiveViewportChangedEventArgs(Rect const& visible, Rect const& maximum, double x, double y) :
            effective(visible), largest(maximum), dx(x), dy(y) {}

        Rect EffectiveViewport() { return effective; }
        Rect MaxViewport() { return largest; }
        double BringIntoViewDistanceX() { return dx; }
        double BringIntoViewDistanceY() { return dy; }

    private:
        Rect effective, largest;
        double dx, dy;
    };
}
