// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ButtonBase.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct ButtonBase : generated::ButtonBaseT<ButtonBase>
    {
        ~ButtonBase();
        void replaced(Property const&, Object const&, Object const&) override;
        void changing_root(bool live) override;
        void subscribe_command(Input::ICommand const&);
        void unsubscribe_command(Input::ICommand const&);
        void refresh_command();
        void update_state(bool) override;
        void prepare() override;
        bool stateDirty{};
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCaptureLost(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const& e) override { OnPointerCaptureLost(e); }
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnKeyUp(Input::KeyRoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void pressed(bool);
        void invoke() override;
        virtual void clicked() {}
        std::optional<event_token> command_token;
        weak_ref<Input::ICommand> subscribed;
        uint64_t commandRevision{};
        mux::runtime::Key pressedKey{};
    };
}
