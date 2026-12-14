// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MenuBarItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MenuBarItem : generated::MenuBarItemT<MenuBarItem>
    {
        MenuBarItem();
        ~MenuBarItem();
        void OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const&) override;
        Object initial(Property const&) override;
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPreviewKeyDown(Input::KeyRoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;
        void invoke() override;
        void open();
        void close();
        bool is_open();
    private:
        Controls::MenuBar bar();
        void refresh();
        void flyout_changed(bool);
        void navigate(Input::KeyRoutedEventArgs const&, bool);
        void detach_button();
        weak_ref<Controls::Button> button;
        mux::runtime::tracker_ref<Controls::MenuBarItemFlyout> menu{ tracking };
        int64_t pressedToken{}, overToken{};
        bool listening{};
    };
}
