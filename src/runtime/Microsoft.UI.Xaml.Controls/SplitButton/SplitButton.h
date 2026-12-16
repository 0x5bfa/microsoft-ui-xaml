// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SplitButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SplitButton : generated::SplitButtonT<SplitButton>
    {
        SplitButton();
        ~SplitButton();
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnKeyUp(Input::KeyRoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void invoke() override;
        void open();
        virtual void primary_click();
        virtual bool checked() { return false; }
    protected:
        bool hasLoaded{};
    private:
        struct Part
        {
            weak_ref<Controls::Button> button;
            Controls::Button::Click_revoker click;
            Visual::PointerEntered_revoker entered;
            Visual::PointerExited_revoker exited;
            Visual::PointerPressed_revoker pointerPressed;
            Visual::PointerReleased_revoker released;
            Visual::PointerCanceled_revoker canceled;
            Visual::PointerCaptureLost_revoker captureLost;
            int64_t pressed{}, over{};
            void disconnect();
        };
        void attach(Part&, hstring const&, bool);
        void update_pointer(Input::PointerRoutedEventArgs const&);
        void disconnect_flyout();
        void execute();
        Part primary, secondary;
        Primitives::FlyoutBase::Opened_revoker opened;
        Primitives::FlyoutBase::Closed_revoker closed;
        weak_ref<Primitives::FlyoutBase> attached;
        int64_t placementToken{};
        bool touch{};
        mux::runtime::Key pressedKey{};
    };
}
