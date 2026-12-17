// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollViewerView.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollViewerView::ScrollViewerView(double horizontal, double vertical, float zoom) : x(horizontal), y(vertical), factor(zoom) {}

    double ScrollViewerView::HorizontalOffset() { return x; }

    double ScrollViewerView::VerticalOffset() { return y; }

    float ScrollViewerView::ZoomFactor() { return factor; }
}
