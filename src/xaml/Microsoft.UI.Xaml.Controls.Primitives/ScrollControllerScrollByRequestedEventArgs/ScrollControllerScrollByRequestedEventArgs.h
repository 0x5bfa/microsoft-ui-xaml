// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ScrollControllerScrollByRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ScrollControllerScrollByRequestedEventArgs : ScrollControllerScrollByRequestedEventArgsT<ScrollControllerScrollByRequestedEventArgs>
    {
        ScrollControllerScrollByRequestedEventArgs(double value, Controls::ScrollingScrollOptions const& settings);
        double OffsetDelta();
        Controls::ScrollingScrollOptions Options();
        int32_t CorrelationId();
        void CorrelationId(int32_t value);

    private:
        double offset;
        Controls::ScrollingScrollOptions options;
        int32_t id{ -1 };
    };
}
