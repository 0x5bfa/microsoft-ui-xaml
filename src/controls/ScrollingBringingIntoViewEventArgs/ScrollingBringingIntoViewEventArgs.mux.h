// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ScrollingBringingIntoViewEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollingBringingIntoViewEventArgs : mux::runtime::Tracked<ScrollingBringingIntoViewEventArgs,
        ScrollingBringingIntoViewEventArgsT<ScrollingBringingIntoViewEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        ScrollingBringingIntoViewEventArgs(int32_t correlation, Xaml::BringIntoViewRequestedEventArgs const& args,
            double horizontal, double vertical) : id(correlation), x(horizontal), y(vertical) { request.set(args); }

        int32_t CorrelationId() { return id; }
        Xaml::BringIntoViewRequestedEventArgs RequestEventArgs() { return request.get(); }
        double TargetHorizontalOffset() { return x; }
        double TargetVerticalOffset() { return y; }
        ScrollingSnapPointsMode SnapPointsMode() { return mode; }
        void SnapPointsMode(ScrollingSnapPointsMode value) { mode = value; }
        bool Cancel() { return cancel; }
        void Cancel(bool value) { cancel = value; }

    private:
        int32_t id;
        double x, y;
        mux::runtime::tracker_ref<Xaml::BringIntoViewRequestedEventArgs> request{ tracking };
        ScrollingSnapPointsMode mode{ ScrollingSnapPointsMode::Ignore };
        bool cancel{};
    };
}
