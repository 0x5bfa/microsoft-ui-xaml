// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.CalendarViewDayItemChangingEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    CalendarViewDayItemChangingEventArgs::CalendarViewDayItemChangingEventArgs(Controls::CalendarViewDayItem const& container, bool recycling) :
            recycle(recycling) { item.set(container); }

    Controls::CalendarViewDayItem CalendarViewDayItemChangingEventArgs::Item() const { return item.get(); }

    bool CalendarViewDayItemChangingEventArgs::InRecycleQueue() const { return recycle; }

    uint32_t CalendarViewDayItemChangingEventArgs::Phase() const { return phase; }

    void CalendarViewDayItemChangingEventArgs::RegisterUpdateCallback(Handler const& handler) { RegisterUpdateCallback(phase + 1, handler); }

    void CalendarViewDayItemChangingEventArgs::RegisterUpdateCallback(uint32_t next, Handler const& handler)
    {
            if (!handler || next <= phase) throw hresult_invalid_argument();
            callback.set(handler);
            requested = next;
        }

    uint32_t CalendarViewDayItemChangingEventArgs::next_phase() const { return requested; }

    bool CalendarViewDayItemChangingEventArgs::pending() const { return !!callback.get(); }

    void CalendarViewDayItemChangingEventArgs::advance(Controls::CalendarView const& sender)
    {
            auto handler = callback.get();
            callback.set(nullptr);
            phase = requested;
            handler(sender, get_strong().as<Controls::CalendarViewDayItemChangingEventArgs>());
        }

    void CalendarViewDayItemChangingEventArgs::reset()
    {
            callback.set(nullptr);
            item.set(nullptr);
        }
}
