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

        DispatcherTimer()
        {
            auto queue = UI::Dispatching::DispatcherQueue::GetForCurrentThread();
            if (!queue) throw hresult_wrong_thread();
            timer = queue.CreateTimer();
            timer.IsRepeating(true);
            timer.Tick([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->tick();
            });
        }
        ~DispatcherTimer() { if (timer) timer.Stop(); }
        Span Interval() { tracking.check_thread(); return interval; }
        void Interval(Span const& value)
        {
            tracking.check_thread();
            // XAML keeps negative intervals, which are already due when scheduled.
            timer.Interval(value < Span::zero() ? Span::zero() : value);
            interval = value;
        }
        bool IsEnabled() { tracking.check_thread(); return timer.IsRunning(); }
        void Start() { tracking.check_thread(); timer.Start(); }
        void Stop() { tracking.check_thread(); timer.Stop(); }
        event_token Tick(Handler const& value)
        {
            tracking.check_thread();
            handlers.try_emplace(++token, tracking).first->second.set(value);
            return { token };
        }
        void Tick(event_token const& value) noexcept { handlers.erase(value.value); }
    private:
        void tick()
        {
            if (!IsEnabled() || raising) return;
            raising = true;
            struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ raising };
            std::vector<Handler> snapshot;
            for (auto& [_, callback] : handlers) snapshot.push_back(callback.get());
            auto sender = get_strong().as<Xaml::DispatcherTimer>();
            for (auto const& handler : snapshot) if (handler) handler(sender, nullptr);
        }
        Timer timer{ nullptr };
        Span interval{};
        int64_t token{};
        bool raising{};
        std::map<int64_t, mux::runtime::tracker_ref<Handler>> handlers;
    };
}
