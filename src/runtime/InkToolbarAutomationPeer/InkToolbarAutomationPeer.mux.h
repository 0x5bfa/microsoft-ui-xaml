// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.InkToolbarAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct InkToolbarAutomationPeer : generated::InkToolbarAutomationPeerT<InkToolbarAutomationPeer>
    {
        InkToolbarAutomationPeer(Controls::InkToolbar const& owner);

        // IAutomationPeerOverrides
        hstring GetClassNameCore() override;
        Automation::Peers::AutomationControlType GetAutomationControlTypeCore() override;
    };
}
