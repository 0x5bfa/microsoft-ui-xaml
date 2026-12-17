// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ScrollingBringingIntoViewEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ScrollingBringingIntoViewEventArgs::ScrollingBringingIntoViewEventArgs(int32_t correlation, Xaml::BringIntoViewRequestedEventArgs const& args,
            double horizontal, double vertical) : id(correlation), x(horizontal), y(vertical) { request.set(args); }

    int32_t ScrollingBringingIntoViewEventArgs::CorrelationId() { return id; }

    Xaml::BringIntoViewRequestedEventArgs ScrollingBringingIntoViewEventArgs::RequestEventArgs() { return request.get(); }

    double ScrollingBringingIntoViewEventArgs::TargetHorizontalOffset() { return x; }

    double ScrollingBringingIntoViewEventArgs::TargetVerticalOffset() { return y; }

    ScrollingSnapPointsMode ScrollingBringingIntoViewEventArgs::SnapPointsMode() { return mode; }

    void ScrollingBringingIntoViewEventArgs::SnapPointsMode(ScrollingSnapPointsMode value) { mode = value; }

    bool ScrollingBringingIntoViewEventArgs::Cancel() { return cancel; }

    void ScrollingBringingIntoViewEventArgs::Cancel(bool value) { cancel = value; }
}
