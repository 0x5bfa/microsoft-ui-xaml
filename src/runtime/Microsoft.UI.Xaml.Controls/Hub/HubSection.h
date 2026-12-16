// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.HubSection.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct HubSection : generated::HubSectionT<HubSection>
    {
        HubSection();
        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        Peer OnCreateAutomationPeer() override;
        Controls::Hub ParentHub() { return m_parent.get(); }
        void ParentHub(Controls::Hub const&);
        void RefreshHeader();
        bool FocusHeader(Xaml::FocusState);
        bool TakeFocus(Xaml::FocusState, bool last);
        void loaded(bool, bool) override;

    private:
        void Disconnect();
        weak_ref<Controls::Hub> m_parent;
        Controls::Button::Click_revoker m_headerClick, m_moreClick;
        Visual::KeyDown_revoker m_key;
        Element::Loaded_revoker m_headerLoaded;
        Xaml::FocusState m_requestedFocus{ Xaml::FocusState::Unfocused };
        bool m_last{}, m_defaultContent{};
    };
}
