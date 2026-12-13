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
    private:
        void disconnect_command();
        void refresh_command();
        void command_property(Identifier const&);
        event_token commandToken{};
        weak_ref<Input::ICommand> subscribed;
        std::vector<std::pair<Identifier, int64_t>> commandProperties;
    };
}
