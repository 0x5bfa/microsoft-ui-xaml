// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.ListViewItemTemplateSettings.mux.g.h"
#include "Controls.ListViewItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ListViewItem : generated::ListViewItemT<ListViewItem>
    {
        using Settings = Primitives::ListViewItemTemplateSettings;
        using SettingsImpl = Primitives::implementation::ListViewItemTemplateSettings;
        Settings TemplateSettings();
        void drag_count(int32_t count);
        Peer OnCreateAutomationPeer() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        bool pointer_over() const;
        bool is_pressed() const;
        Visual default_content() override;
        void update_state(bool) override;
        void paint(Surface&, Rect const&, double) override;
    private:
        mux::runtime::tracker_ref<Settings> settings{ tracking };
    };
}
