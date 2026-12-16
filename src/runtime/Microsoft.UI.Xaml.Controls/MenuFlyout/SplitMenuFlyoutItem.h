// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SplitMenuFlyoutItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SplitMenuFlyoutItem : generated::SplitMenuFlyoutItemT<SplitMenuFlyoutItem>
    {
        using ButtonPart = Primitives::ButtonBase;
        using List = winrt::Windows::Foundation::Collections::IVector<Controls::MenuFlyoutItemBase>;
        ~SplitMenuFlyoutItem();
        List Items();
        Visual default_content() override;
        void OnApplyTemplate() override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnKeyUp(Input::KeyRoutedEventArgs const&) override;
        void OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const&) override;
        void changing_root(bool) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;
        Peer OnCreateAutomationPeer() override;
        bool expanded() override;
        void expand();
        void collapse();
        bool focus_part(bool secondary, Xaml::FocusState);
        ButtonPart primary_button() { return primary.button.get(); }

    private:
        struct Part
        {
            weak_ref<ButtonPart> button;
            ButtonPart::Click_revoker click;
            Visual::PointerEntered_revoker entered;
            Visual::PointerExited_revoker exited;
            int64_t pressed{}, over{};
            void detach();
        };
        void detach();
        void attach(Part&, hstring const&, bool);
        void update_name();
        Controls::MenuFlyout ensure_menu();
        void refresh_style();
        void refresh_items();
        void menu_changed();
        void schedule(bool open);
        void click(bool secondary);

        Part primary, secondary;
        mux::runtime::tracker_ref<Controls::MenuFlyout> submenu{ tracking };
        UI::Dispatching::DispatcherQueueTimer timer{ nullptr };
        Visual::PointerEntered_revoker enteredMenu;
        Visual::PointerExited_revoker exitedMenu;
        bool customName{}, openOnTick{}, refreshPending{};
    };
}
