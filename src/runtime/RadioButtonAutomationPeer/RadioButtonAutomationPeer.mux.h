// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.RadioButtonAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct RadioButtonAutomationPeer : RadioButtonAutomationPeerT<RadioButtonAutomationPeer, ToggleButtonAutomationPeer>
    {
        using PeerBase = RadioButtonAutomationPeerT<RadioButtonAutomationPeer, ToggleButtonAutomationPeer>;
        explicit RadioButtonAutomationPeer(Controls::RadioButton const& value) : PeerBase(value) {}
        hstring GetClassNameCore() override { return L"RadioButton"; }
        Type GetAutomationControlTypeCore() override { return Type::RadioButton; }
        Object GetPatternCore(Pattern const& pattern) override
        {
            return pattern == Pattern::SelectionItem ? get_strong().as<Object>() : nullptr;
        }
        Provider SelectionContainer() { return nullptr; }
        bool IsSelected() { return ToggleState() == Automation::ToggleState::On; }
        void Select() { Toggle(); }
        void AddToSelection() { if (!IsSelected()) throw hresult_error(HRESULT(0x80131509)); }
        void RemoveFromSelection() { if (IsSelected()) throw hresult_error(HRESULT(0x80131509)); }
    };
}
