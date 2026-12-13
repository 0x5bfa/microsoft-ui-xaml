// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.RepeatButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct RepeatButton : generated::RepeatButtonT<RepeatButton>
    {
        static int32_t DefaultDelay() { return 500; }
        static int32_t DefaultInterval() { return 33; }
        Object initial(Property const&) override;
        void replacing(Property const&, Object const&, Object const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        Peer OnCreateAutomationPeer() override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void changing_root(bool live) override;
        void update_state(bool transitions) override;

    private:
        void schedule(int32_t);
        void stop();
        bool repeating();
        UI::Dispatching::DispatcherQueueTimer m_timer{ nullptr };
        std::optional<uint32_t> m_pointerId;
    };
}
