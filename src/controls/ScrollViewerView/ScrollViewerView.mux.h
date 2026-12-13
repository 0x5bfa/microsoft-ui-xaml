// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollViewerView.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollViewerView : ScrollViewerViewT<ScrollViewerView>
    {
        ScrollViewerView(double horizontal, double vertical, float zoom) : x(horizontal), y(vertical), factor(zoom) {}
        double HorizontalOffset() { return x; }
        double VerticalOffset() { return y; }
        float ZoomFactor() { return factor; }

    private:
        double x, y;
        float factor;
    };
}
