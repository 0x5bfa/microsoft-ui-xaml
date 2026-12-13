// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ToggleSwitch.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ToggleSwitch : generated::ToggleSwitchT<ToggleSwitch>
    {
        ToggleSwitch();
        Primitives::ToggleSwitchTemplateSettings TemplateSettings() { return m_settings.get(); }
        Peer OnCreateAutomationPeer() override;
        Visual default_content() override;
        void OnApplyTemplate() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnKeyUp(Input::KeyRoutedEventArgs const&) override;
        void OnPointerEntered(Input::PointerRoutedEventArgs const&) override;
        void OnPointerExited(Input::PointerRoutedEventArgs const&) override;
        void OnTapped(Input::TappedRoutedEventArgs const&) override;
        void invoke() override;
        void OnToggled();
        void OnHeaderChanged(Object const&, Object const&);
        void OnOnContentChanged(Object const&, Object const&);
        void OnOffContentChanged(Object const&, Object const&);
        void replaced(Property const&, Object const&, Object const&) override;
        void update_state(bool transitions) override;

    private:
        mux::runtime::tracker_ref<Primitives::ToggleSwitchTemplateSettings> m_settings{ tracking };
        Primitives::Thumb::DragStarted_revoker m_started;
        Primitives::Thumb::DragDelta_revoker m_delta;
        Primitives::Thumb::DragCompleted_revoker m_completed;
        Element::SizeChanged_revoker m_resized, m_boundsResized, m_knobResized;
        struct Part
        {
            weak_ref<Media::TranslateTransform> transform;
            double minimum{}, maximum{}, translation{};
        };
        Part m_knob, m_curtain;
        bool m_over{}, m_dragging{}, m_moved{}, m_keyDown{};
        void update_geometry();
        void translate();
        void complete(bool canceled);
        void update_presenters();
    };
}
