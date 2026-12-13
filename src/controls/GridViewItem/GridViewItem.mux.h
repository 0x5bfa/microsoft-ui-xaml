// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.GridViewItemTemplateSettings.mux.g.h"
#include "Controls.GridViewItem.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct GridViewItem : generated::GridViewItemT<GridViewItem>
    {
        using Settings = Primitives::GridViewItemTemplateSettings;
        using SettingsImpl = Primitives::implementation::GridViewItemTemplateSettings;
        Settings TemplateSettings()
        {
            if (!settings.get()) settings.set(make_self<SettingsImpl>().as<Settings>());
            return settings.get();
        }
        void drag_count(int32_t count)
        {
            get_self<SettingsImpl>(TemplateSettings())->update(SettingsImpl::DragItemsCountDescriptor,
                Source::Inherited, box_value(count));
            update_state(true);
        }
        Peer OnCreateAutomationPeer() override
        {
            return Automation::Peers::GridViewItemAutomationPeer(self().as<Controls::GridViewItem>());
        }
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnPointerPressed(Input::PointerRoutedEventArgs const&) override;
        bool pointer_over() const { return pointerOver; }
        bool is_pressed() const { return pressed; }
        Visual default_content() override;
        void update_state(bool) override;
        void paint(Surface&, Rect const&, double) override;
    private:
        mux::runtime::tracker_ref<Settings> settings{ tracking };
    };
}
