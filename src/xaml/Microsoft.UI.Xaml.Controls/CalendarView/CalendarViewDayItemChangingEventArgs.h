// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.CalendarViewDayItemChangingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct CalendarViewDayItemChangingEventArgs : mux::runtime::Tracked<CalendarViewDayItemChangingEventArgs,
        CalendarViewDayItemChangingEventArgsT<CalendarViewDayItemChangingEventArgs,
            ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::CalendarView,
            Controls::CalendarViewDayItemChangingEventArgs>;

        CalendarViewDayItemChangingEventArgs(Controls::CalendarViewDayItem const& container, bool recycling);
        Controls::CalendarViewDayItem Item() const;
        bool InRecycleQueue() const;
        uint32_t Phase() const;

        void RegisterUpdateCallback(Handler const& handler);
        void RegisterUpdateCallback(uint32_t next, Handler const& handler);

        uint32_t next_phase() const;
        bool pending() const;
        void advance(Controls::CalendarView const& sender);
        void reset();

    private:
        bool const recycle;
        uint32_t phase{}, requested{};
        mux::runtime::tracker_ref<Controls::CalendarViewDayItem> item{ tracking };
        mux::runtime::tracker_ref<Handler> callback{ tracking };
    };
}
