// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.Primitives.ScrollControllerScrollToRequestedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    ScrollControllerScrollToRequestedEventArgs::ScrollControllerScrollToRequestedEventArgs(double value, Controls::ScrollingScrollOptions const& settings) :
            offset(value), options(settings) {}

    double ScrollControllerScrollToRequestedEventArgs::Offset() { return offset; }

    Controls::ScrollingScrollOptions ScrollControllerScrollToRequestedEventArgs::Options() { return options; }

    int32_t ScrollControllerScrollToRequestedEventArgs::CorrelationId() { return id; }

    void ScrollControllerScrollToRequestedEventArgs::CorrelationId(int32_t value) { id = value; }
}
