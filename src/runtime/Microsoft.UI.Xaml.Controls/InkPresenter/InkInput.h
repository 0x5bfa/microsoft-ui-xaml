// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <dcomp.h>
#include <windows.ui.input.inking.h>
#include <inkpresenterdesktop.h>
#include <winrt/Windows.Devices.Input.h>
#include <winrt/Windows.UI.Input.h>
#include <winrt/Windows.UI.Input.Inking.h>
#include <winrt/Windows.UI.Input.Inking.Core.h>
#include <atomic>
#include <mutex>


namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace inking = winrt::Windows::UI::Input::Inking;
    namespace muxc = winrt::Microsoft::UI::Xaml::Controls;

    // winrt::event plus a "has handlers" flag the ink thread can read without a data race. winrt::event's own
    // operator bool reads its handler list unsynchronized, while add/remove (from any thread) replace it. Here add and
    // remove run under m_lock and publish the result to an atomic, so HasHandlers never touches the handler list.
    template <typename Handler>
    class InkTrackedEvent
    {
    public:
        winrt::event_token add(Handler const& handler)
        {
            winrt::slim_lock_guard const guard(m_lock);
            auto token = m_event.add(handler);
            m_hasHandlers.store(true, std::memory_order_release);
            return token;
        }

        void remove(winrt::event_token const& token) noexcept
        {
            winrt::slim_lock_guard const guard(m_lock);
            m_event.remove(token);
            m_hasHandlers.store(static_cast<bool>(m_event), std::memory_order_release);
        }

        template <typename... Args>
        void operator()(Args const&... args) { m_event(args...); }

        bool HasHandlers() const noexcept { return m_hasHandlers.load(std::memory_order_acquire); }

    private:
        winrt::event<Handler> m_event;
        winrt::slim_mutex m_lock;
        std::atomic<bool> m_hasHandlers{ false };
    };
}
