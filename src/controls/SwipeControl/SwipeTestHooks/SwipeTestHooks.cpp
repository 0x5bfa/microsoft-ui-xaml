// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_SWIPECONTROL)
    SwipeTestHooks::Control SwipeTestHooks::GetLastInteractedWithSwipeControl()
    {
        return Swipe::GetLastInteractedWithSwipeControl();
    }

    bool SwipeTestHooks::GetIsOpen(Control const& value)
    {
        auto control = value ? value : GetLastInteractedWithSwipeControl();
        return control && get_self<Swipe>(control)->GetIsOpen();
    }

    bool SwipeTestHooks::GetIsIdle(Control const& value)
    {
        auto control = value ? value : GetLastInteractedWithSwipeControl();
        return control && get_self<Swipe>(control)->GetIsIdle();
    }
#else
#include "Microsoft.UI.Private.Controls.SwipeTestHooks.factory.g.inl"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    event_token SwipeTestHooks::LastInteractedWithSwipeControlChanged(Changed const& handler) { return last.add(handler); }

    void SwipeTestHooks::LastInteractedWithSwipeControlChanged(event_token const& token) noexcept { last.remove(token); }

    event_token SwipeTestHooks::OpenedStatusChanged(Status const& handler) { return opened.add(handler); }

    void SwipeTestHooks::OpenedStatusChanged(event_token const& token) noexcept { opened.remove(token); }

    event_token SwipeTestHooks::IdleStatusChanged(Status const& handler) { return idle.add(handler); }

    void SwipeTestHooks::IdleStatusChanged(event_token const& token) noexcept { idle.remove(token); }
}
#endif
