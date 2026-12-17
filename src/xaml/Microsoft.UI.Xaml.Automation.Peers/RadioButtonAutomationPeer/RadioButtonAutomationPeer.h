// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.RadioButtonAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct RadioButtonAutomationPeer : RadioButtonAutomationPeerT<RadioButtonAutomationPeer, ToggleButtonAutomationPeer>
    {
        using PeerBase = RadioButtonAutomationPeerT<RadioButtonAutomationPeer, ToggleButtonAutomationPeer>;
        explicit RadioButtonAutomationPeer(Controls::RadioButton const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const& pattern) override;
        Provider SelectionContainer();
        bool IsSelected();
        void Select();
        void AddToSelection();
        void RemoveFromSelection();
    };
}
