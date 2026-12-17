// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollingScrollCompletedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollingScrollCompletedEventArgs::ScrollingScrollCompletedEventArgs(int32_t correlation, Result status ) :
            result(status), id(correlation) {}

    int32_t ScrollingScrollCompletedEventArgs::CorrelationId() { return id; }
}
