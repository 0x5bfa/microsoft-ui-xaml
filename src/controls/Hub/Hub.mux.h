// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Hub.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Hub : generated::HubT<Hub>
    {
        using Section = Controls::HubSection;
        using List = std::vector<Section>;
        using Vector = winrt::Windows::Foundation::Collections::IVector<Section>;
        using Headers = winrt::Windows::Foundation::Collections::IObservableVector<Object>;
        using Location = Controls::SemanticZoomLocation;

        Hub();
        static int32_t DefaultDefaultSectionIndex() { return -1; }
        static auto DefaultOrientation() { return Controls::Orientation::Horizontal; }
        Vector Sections();
        Vector SectionsInView() { return m_visible.get(); }
        Headers SectionHeaders() { return m_headers.get(); }
        void ScrollToSection(Section const&);
        void HeaderChanged(Section const&);
        void HeaderClicked(Section const&);
        bool Navigate(Section const&, winrt::Windows::System::VirtualKey);
        double HeaderHeight();
        void InitializeViewChange();
        void CompleteViewChange();
        void MakeVisible(Location const&);
        void StartViewChangeFrom(Location const&, Location const&);
        void StartViewChangeTo(Location const&, Location const&);
        void CompleteViewChangeFrom(Location const&, Location const&);
        void CompleteViewChangeTo(Location const&, Location const&);

        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool transitions) override;
        Peer OnCreateAutomationPeer() override;

    private:
        void SectionsChanged(List const&, List const&);
        void Disconnect();
        void PanelLoaded();
        void RefreshHeaders();
        void UpdateVisible();
        void TransferFocus(Section const&);
        void ScheduleScroll(Section const&);
        Section Resolve(Object const&);

        mux::runtime::tracker_ref<Vector> m_sections{ tracking }, m_visible{ tracking };
        mux::runtime::tracker_ref<Headers> m_headers{ tracking };
        mux::runtime::tracker_ref<Section> m_pending{ tracking };
        weak_ref<Controls::Panel> m_panel;
        weak_ref<Controls::ScrollViewer> m_viewer;
        weak_ref<Element> m_header;
        Element::SizeChanged_revoker m_size;
        Element::Loaded_revoker m_loaded;
        Element::Unloaded_revoker m_unloaded;
        Element::LayoutUpdated_revoker m_layout;
        Controls::ScrollViewer::ViewChanged_revoker m_viewChanged;
        bool m_defaultContent{}, m_layoutReady{}, m_panelLoaded{}, m_zooming{}, m_transferFocus{};
        Xaml::FocusState m_focus{ Xaml::FocusState::Programmatic };
        uint64_t m_request{};
    };
}
