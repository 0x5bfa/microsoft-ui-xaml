// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MenuFlyoutItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MenuFlyoutItem : generated::MenuFlyoutItemT<MenuFlyoutItem>
    {
        ~MenuFlyoutItem();
        Object initial(Property const&) override;
        Peer OnCreateAutomationPeer() override;
        void invoke() override;
        void replaced(Property const&, Object const&, Object const&) override;
        bool has_icon() override { return !!Icon(); }
        double accelerator_width();
        void accelerator_width(double);
    protected:
        void changing_root(bool) override;
    private:
        void subscribe_command(Input::ICommand const&);
        void unsubscribe_command(Input::ICommand const&);
        void refresh_command();
        std::optional<event_token> command_token;
        weak_ref<Input::ICommand> subscribed;
        uint64_t commandRevision{};
    };
}
