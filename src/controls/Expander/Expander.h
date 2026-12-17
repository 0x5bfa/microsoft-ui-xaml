// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Expander.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct Expander : generated::ExpanderT<Expander>
    {
        Expander();
        Visual default_content() override;
        void OnApplyTemplate() override;
        Peer OnCreateAutomationPeer() override;
        void replaced(Property const&, Object const&, Object const&) override;

    private:
        void UpdateExpandState(bool transitions);
        void UpdateDirection(bool transitions);
        void SetContentHeight(double);
        void ConnectHeader(Peer const& source);
        Xaml::FrameworkElement::SizeChanged_revoker m_sizeChanged;
        Primitives::ToggleButton::Checked_revoker m_checked;
        Primitives::ToggleButton::Unchecked_revoker m_unchecked;
    };
}
