// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AppBarToggleButton.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AppBarToggleButton : generated::AppBarToggleButtonT<AppBarToggleButton>
    {
        AppBarToggleButton();
        Object initial(Property const&) override;
        Visual default_content() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool) override;
        void invoke() override;
        Peer OnCreateAutomationPeer() override;

        void configure(Controls::CommandBarDefaultLabelPosition, bool icons, bool toggles, double shortcutWidth,
            std::optional<bool> flyoutLabels = {});
        double accelerator_width();
        Controls::CommandBarDefaultLabelPosition labelPosition{};
        bool showIcons{}, showToggles{};
        std::optional<bool> flyoutLabels;
        std::function<void()> execute;
    };
}
