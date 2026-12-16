// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MenuFlyoutSubItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MenuFlyoutSubItem : generated::MenuFlyoutSubItemT<MenuFlyoutSubItem>
    {
        using List = winrt::Windows::Foundation::Collections::IVector<Controls::MenuFlyoutItemBase>;
        List Items();
        void OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const&) override;
        Peer OnCreateAutomationPeer() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void invoke() override;
        void hover(bool) override;
        void collapse();
        bool expanded() override;
        bool has_icon() override { return !!Icon(); }
        std::optional<bool> check_state() override;
        void update_state(bool) override;
    private:
        Controls::MenuFlyout ensure_menu();
        mux::runtime::tracker_ref<Controls::MenuFlyout> submenu{ tracking };
        UI::Dispatching::DispatcherQueueTimer timer{ nullptr };
    };
}
