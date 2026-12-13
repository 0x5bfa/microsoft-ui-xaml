// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ToggleMenuFlyoutItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ToggleMenuFlyoutItem : generated::ToggleMenuFlyoutItemT<ToggleMenuFlyoutItem>
    {
        Peer OnCreateAutomationPeer() override;
        void invoke() override;
        void replaced(Property const&, Object const&, Object const&) override;
        std::optional<bool> check_state() override { return IsChecked(); }
    };
}
