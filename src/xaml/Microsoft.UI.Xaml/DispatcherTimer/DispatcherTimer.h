// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "DispatcherTimer.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DispatcherTimer : mux::runtime::Tracked<DispatcherTimer, DispatcherTimerT<DispatcherTimer, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Span = winrt::Windows::Foundation::TimeSpan;
        using Handler = winrt::Windows::Foundation::EventHandler<mux::runtime::Object>;
        using Timer = UI::Dispatching::DispatcherQueueTimer;

        DispatcherTimer();
        ~DispatcherTimer();
        Span Interval();
        void Interval(Span const& value);
        bool IsEnabled();
        void Start();
        void Stop();
        event_token Tick(Handler const& value);
        void Tick(event_token const& value) noexcept;
    private:
        void tick();
        Timer timer{ nullptr };
        Span interval{};
        int64_t token{};
        bool raising{};
        std::map<int64_t, mux::runtime::tracker_ref<Handler>> handlers;
    };
}
