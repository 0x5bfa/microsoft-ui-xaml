// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ProgressRing.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ProgressRing : generated::ProgressRingT<ProgressRing>
    {
        ProgressRing();
        static bool DefaultIsActive() { return true; }
        static bool DefaultIsIndeterminate() { return true; }
        static double DefaultMaximum() { return 100.; }
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void loaded(bool, bool) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void paint(Surface&, Rect const&, double) override;

    private:
        void UpdateTemplateSettings(double width);
        void UpdateStates();
        void UpdateSource();
        void UpdateColors();
        void UpdateProgress();
        void Stop();
        void ReleaseVisual();
        mux::runtime::tracker_ref<Controls::IAnimatedVisualPlayer> m_player{ tracking };
        mux::runtime::tracker_ref<Controls::IAnimatedVisualSource> m_source{ tracking };
        mux::runtime::tracker_ref<Controls::IAnimatedVisual> m_visual{ tracking };
        UI::Composition::CompositionPropertySet m_theme{ nullptr };
        double m_oldValue{};
        bool m_indeterminate{}, m_updatingRange{};
    };
}
