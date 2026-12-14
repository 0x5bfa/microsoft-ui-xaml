// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.PipsPager.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PipsPager : generated::PipsPagerT<PipsPager>
    {
        PipsPager();
        ~PipsPager();
        static int32_t DefaultNumberOfPages() { return -1; }
        static int32_t DefaultMaxVisiblePips() { return 5; }
        static auto DefaultOrientation() { return Controls::Orientation::Horizontal; }
        static auto DefaultPreviousButtonVisibility() { return PipsPagerButtonVisibility::Collapsed; }
        static auto DefaultNextButtonVisibility() { return PipsPagerButtonVisibility::Collapsed; }

        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnPointerCanceled(Input::PointerRoutedEventArgs const&) override;
        void OnGotFocus(Xaml::RoutedEventArgs const&) override;
        void OnLostFocus(Xaml::RoutedEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        Peer OnCreateAutomationPeer() override;
        Visual GetSelectedItem();

    private:
        bool horizontal() { return Orientation() == Controls::Orientation::Horizontal; }
        bool wrap() { return WrapMode() == PipsPagerWrapMode::Wrap; }
        void Disconnect();
        void UpdateLayoutVirtualization();
        void RestoreLayoutVirtualization();
        void UpdatePipsItems();
        void UpdateNavigationButtonVisualStates();
        void UpdateOrientation();
        void UpdateSelectedPip(int32_t previous);
        void OnSelectedPageIndexChanged(int32_t previous);
        void ApplyStyle(Element const&, bool selected);
        Size GetDesiredPipSize(bool selected);
        void PreparePip(Visual const&, int32_t index);
        void Navigate(bool next);

        using Repeater = Controls::ItemsRepeater;
        using Button = Controls::Button;
        using Viewer = Controls::ScrollViewer;
        weak_ref<Repeater> m_repeater;
        weak_ref<Viewer> m_viewer;
        weak_ref<Controls::StackLayout> m_layout;
        bool m_virtualizing{ true };
        int64_t m_layoutToken{};
        Button::Click_revoker m_previous, m_next;
        Repeater::ElementPrepared_revoker m_prepared;
        Repeater::ElementClearing_revoker m_clearing;
        Repeater::ElementIndexChanged_revoker m_indexChanged;
        Visual::GettingFocus_revoker m_gettingFocus;
        Visual::BringIntoViewRequested_revoker m_bringPip, m_bringViewer;
        std::map<void*, Primitives::ButtonBase::Click_revoker> m_clicks;
        bool m_pointerOver{}, m_focused{}, m_defaultContent{};
    };
}
