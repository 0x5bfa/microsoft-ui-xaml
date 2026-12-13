// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.PagerControl.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PagerControl : generated::PagerControlT<PagerControl>
    {
        PagerControl();
        static bool DefaultButtonPanelAlwaysShowFirstLastPageIndex() { return true; }
        Visual default_content() override;
        void OnApplyTemplate() override;
        Peer OnCreateAutomationPeer() override;
        void replaced(Property const&, Object const&, Object const&) override;
        Visual GetSelectedItem();

    private:
        using Mode = Controls::PagerControlDisplayMode;
        Mode EffectiveMode();
        void Disconnect();
        void Navigate(int button);
        void Refresh();
        void UpdateButtons();
        void UpdateNumberPanel();
        void MoveIndicator();
        void SelectionChanged(int32_t previous);

        bool m_defaultContent{}, m_updating{}, m_ready{};
        weak_ref<Controls::ComboBox> m_combo;
        weak_ref<Controls::NumberBox> m_number;
        weak_ref<Controls::ItemsRepeater> m_repeater;
        weak_ref<Element> m_indicator;
        Visual::KeyDown_revoker m_key;
        Element::LayoutUpdated_revoker m_layout;
        Controls::ComboBox::SelectionChanged_revoker m_selection;
        Controls::NumberBox::ValueChanged_revoker m_value;
        Controls::Button::Click_revoker m_clicks[4];
        std::vector<int32_t> m_pages;
        int32_t m_count{}, m_selectedButton{ -1 };
    };
}
