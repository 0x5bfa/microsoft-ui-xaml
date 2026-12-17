// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollingZoomStartingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollingZoomStartingEventArgs::ScrollingZoomStartingEventArgs(int32_t correlation, double horizontal, double vertical, float zoom) :
            id(correlation), x(horizontal), y(vertical), factor(zoom) {}

    int32_t ScrollingZoomStartingEventArgs::CorrelationId() { return id; }

    double ScrollingZoomStartingEventArgs::HorizontalOffset() { return x; }

    double ScrollingZoomStartingEventArgs::VerticalOffset() { return y; }

    float ScrollingZoomStartingEventArgs::ZoomFactor() { return factor; }
}
