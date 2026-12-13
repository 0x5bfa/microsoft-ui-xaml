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

        CalendarViewDayItemChangingEventArgs(Controls::CalendarViewDayItem const& container, bool recycling) :
            recycle(recycling) { item.set(container); }
        Controls::CalendarViewDayItem Item() const { return item.get(); }
        bool InRecycleQueue() const { return recycle; }
        uint32_t Phase() const { return phase; }

        void RegisterUpdateCallback(Handler const& handler) { RegisterUpdateCallback(phase + 1, handler); }
        void RegisterUpdateCallback(uint32_t next, Handler const& handler)
        {
            if (!handler || next <= phase) throw hresult_invalid_argument();
            callback.set(handler);
            requested = next;
        }

        uint32_t next_phase() const { return requested; }
        bool pending() const { return !!callback.get(); }
        void advance(Controls::CalendarView const& sender)
        {
            auto handler = callback.get();
            callback.set(nullptr);
            phase = requested;
            handler(sender, get_strong().as<Controls::CalendarViewDayItemChangingEventArgs>());
        }
        void reset()
        {
            callback.set(nullptr);
            item.set(nullptr);
        }

    private:
        bool const recycle;
        uint32_t phase{}, requested{};
        mux::runtime::tracker_ref<Controls::CalendarViewDayItem> item{ tracking };
        mux::runtime::tracker_ref<Handler> callback{ tracking };
    };
}
