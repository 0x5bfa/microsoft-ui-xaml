// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ListViewBaseHeaderItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ListViewBaseHeaderItem : generated::ListViewBaseHeaderItemT<ListViewBaseHeaderItem>
    {
        bool can_invoke();
        void invoke() override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override { over = true; update_state(true); }
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override { over = pressed = false; update_state(true); }
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override { pressed = false; update_state(true); }
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnKeyUp(Input::KeyRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override { update_state(true); }
        void OnLostFocus(Xaml::RoutedEventArgs const&) override { pressed = false; update_state(true); }
        void update_state(bool) override;
        int32_t groupIndex{ -1 };
    private:
        bool over{}, pressed{};
    };
}
