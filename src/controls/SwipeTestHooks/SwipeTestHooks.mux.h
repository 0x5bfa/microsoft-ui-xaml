// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Microsoft.UI.Private.Controls.SwipeTestHooks.g.h"

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    struct SwipeTestHooks : SwipeTestHooksT<SwipeTestHooks>
    {
        using Control = Xaml::Controls::SwipeControl;
        using Object = winrt::Windows::Foundation::IInspectable;
        using Changed = winrt::Windows::Foundation::TypedEventHandler<Object, Object>;
        using Status = winrt::Windows::Foundation::TypedEventHandler<Control, Object>;

        static Control GetLastInteractedWithSwipeControl();
        static bool GetIsOpen(Control const&);
        static bool GetIsIdle(Control const&);
        static event_token LastInteractedWithSwipeControlChanged(Changed const& handler) { return last.add(handler); }
        static void LastInteractedWithSwipeControlChanged(event_token const& token) noexcept { last.remove(token); }
        static event_token OpenedStatusChanged(Status const& handler) { return opened.add(handler); }
        static void OpenedStatusChanged(event_token const& token) noexcept { opened.remove(token); }
        static event_token IdleStatusChanged(Status const& handler) { return idle.add(handler); }
        static void IdleStatusChanged(event_token const& token) noexcept { idle.remove(token); }

        inline static event<Changed> last;
        inline static event<Status> opened, idle;
    };
}
