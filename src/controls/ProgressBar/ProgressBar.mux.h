// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ProgressBar.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ProgressBar : generated::ProgressBarT<ProgressBar>
    {
        ProgressBar();
        Visual default_content() override;
        // The root of the built-in template already paints the chrome and applies padding.
        Xaml::Thickness inset() override { return {}; }
        void paint(Surface& surface, Rect const& area, double opacity) override
        {
            if (!visual.get()) Control::paint(surface, area, opacity);
        }
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void loaded(bool, bool) override;

    private:
        void UpdateDefaultBrushes();
        void UpdateIndicator();
        void UpdateTemplateSettings();
        void UpdateStates();
        void AnimateIndicators(bool);
        mux::runtime::tracker_ref<Media::Animation::Storyboard> m_animation{ tracking };
        Xaml::FrameworkElement::SizeChanged_revoker m_rootSizeChanged;
    };
}
