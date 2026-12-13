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
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;
        void loaded(bool, bool) override;

    private:
        void UpdateIndicator();
        void UpdateTemplateSettings();
        void UpdateStates();
        void AnimateIndicators(bool);
        mux::runtime::tracker_ref<Media::Animation::Storyboard> m_animation{ tracking };
        Xaml::FrameworkElement::SizeChanged_revoker m_rootSizeChanged;
    };
}
