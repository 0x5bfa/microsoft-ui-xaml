// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DispatcherTimer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    DispatcherTimer::DispatcherTimer()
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

    DispatcherTimer::~DispatcherTimer() { if (timer) timer.Stop(); }

    DispatcherTimer::Span DispatcherTimer::Interval() { tracking.check_thread(); return interval; }

    void DispatcherTimer::Interval(Span const& value)
    {
            tracking.check_thread();
            // XAML keeps negative intervals, which are already due when scheduled.
            timer.Interval(value < Span::zero() ? Span::zero() : value);
            interval = value;
        }

    bool DispatcherTimer::IsEnabled() { tracking.check_thread(); return timer.IsRunning(); }

    void DispatcherTimer::Start() { tracking.check_thread(); timer.Start(); }

    void DispatcherTimer::Stop() { tracking.check_thread(); timer.Stop(); }

    event_token DispatcherTimer::Tick(Handler const& value)
    {
            tracking.check_thread();
            handlers.try_emplace(++token, tracking).first->second.set(value);
            return { token };
        }

    void DispatcherTimer::Tick(event_token const& value) noexcept { handlers.erase(value.value); }

    void DispatcherTimer::tick()
    {
            if (!IsEnabled() || raising) return;
            raising = true;
            struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ raising };
            std::vector<Handler> snapshot;
            for (auto& [_, callback] : handlers) snapshot.push_back(callback.get());
            auto sender = get_strong().as<Xaml::DispatcherTimer>();
            for (auto const& handler : snapshot) if (handler) handler(sender, nullptr);
        }
}
