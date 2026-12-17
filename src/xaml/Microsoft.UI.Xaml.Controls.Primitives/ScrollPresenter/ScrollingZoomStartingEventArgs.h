// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollingZoomStartingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollingZoomStartingEventArgs : ScrollingZoomStartingEventArgsT<ScrollingZoomStartingEventArgs>
    {
        ScrollingZoomStartingEventArgs(int32_t correlation, double horizontal, double vertical, float zoom);
        int32_t CorrelationId();
        double HorizontalOffset();
        double VerticalOffset();
        float ZoomFactor();

    private:
        int32_t id;
        double x, y;
        float factor;
    };
}
