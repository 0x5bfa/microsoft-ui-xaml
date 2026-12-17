// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollingScrollStartingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollingScrollStartingEventArgs::ScrollingScrollStartingEventArgs(int32_t correlation, double horizontal, double vertical, float zoom) :
            id(correlation), x(horizontal), y(vertical), factor(zoom) {}

    int32_t ScrollingScrollStartingEventArgs::CorrelationId() { return id; }

    double ScrollingScrollStartingEventArgs::HorizontalOffset() { return x; }

    double ScrollingScrollStartingEventArgs::VerticalOffset() { return y; }

    float ScrollingScrollStartingEventArgs::ZoomFactor() { return factor; }
}
