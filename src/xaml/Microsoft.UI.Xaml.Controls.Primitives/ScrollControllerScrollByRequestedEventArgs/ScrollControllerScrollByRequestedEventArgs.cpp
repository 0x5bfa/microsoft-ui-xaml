// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.ScrollControllerScrollByRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    ScrollControllerScrollByRequestedEventArgs::ScrollControllerScrollByRequestedEventArgs(double value, Controls::ScrollingScrollOptions const& settings) :
            offset(value), options(settings) {}

    double ScrollControllerScrollByRequestedEventArgs::OffsetDelta() { return offset; }

    Controls::ScrollingScrollOptions ScrollControllerScrollByRequestedEventArgs::Options() { return options; }

    int32_t ScrollControllerScrollByRequestedEventArgs::CorrelationId() { return id; }

    void ScrollControllerScrollByRequestedEventArgs::CorrelationId(int32_t value) { id = value; }
}
