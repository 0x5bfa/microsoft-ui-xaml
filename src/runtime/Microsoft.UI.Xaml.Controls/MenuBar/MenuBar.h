// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.MenuBar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct MenuBar : generated::MenuBarT<MenuBar>
    {
        MenuBar();
        Object initial(Property const&) override;
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_positions();
        weak_ref<Controls::MenuBarItem> active;
    private:
        void refresh();
        weak_ref<Controls::ItemsControl> contentRoot;
    };
}
