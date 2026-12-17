// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "EffectiveViewportChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct EffectiveViewportChangedEventArgs : EffectiveViewportChangedEventArgsT<EffectiveViewportChangedEventArgs>
    {
        using Rect = winrt::Windows::Foundation::Rect;
        EffectiveViewportChangedEventArgs(Rect const& visible, Rect const& maximum, double x, double y);

        Rect EffectiveViewport();
        Rect MaxViewport();
        double BringIntoViewDistanceX();
        double BringIntoViewDistanceY();

    private:
        Rect effective, largest;
        double dx, dy;
    };
}
