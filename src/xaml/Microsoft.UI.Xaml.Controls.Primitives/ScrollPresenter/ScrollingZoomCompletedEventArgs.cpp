// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollingZoomCompletedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollingZoomCompletedEventArgs::ScrollingZoomCompletedEventArgs(int32_t correlation, Result status ) :
            result(status), id(correlation) {}

    int32_t ScrollingZoomCompletedEventArgs::CorrelationId() { return id; }
}
