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
            double horizontal, double vertical);

        int32_t CorrelationId();
        Xaml::BringIntoViewRequestedEventArgs RequestEventArgs();
        double TargetHorizontalOffset();
        double TargetVerticalOffset();
        ScrollingSnapPointsMode SnapPointsMode();
        void SnapPointsMode(ScrollingSnapPointsMode value);
        bool Cancel();
        void Cancel(bool value);

    private:
        int32_t id;
        double x, y;
        mux::runtime::tracker_ref<Xaml::BringIntoViewRequestedEventArgs> request{ tracking };
        ScrollingSnapPointsMode mode{ ScrollingSnapPointsMode::Ignore };
        bool cancel{};
    };
}
