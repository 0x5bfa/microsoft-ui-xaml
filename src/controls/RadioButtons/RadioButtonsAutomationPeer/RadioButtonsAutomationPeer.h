// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.RadioButtonsAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct RadioButtonsAutomationPeer : generated::RadioButtonsAutomationPeerT<RadioButtonsAutomationPeer>
    {
        explicit RadioButtonsAutomationPeer(Controls::RadioButtons const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        hstring GetNameCore() override;
    };
}
