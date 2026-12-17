// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.RadioButtonAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    RadioButtonAutomationPeer::RadioButtonAutomationPeer(Controls::RadioButton const& value) : PeerBase(value) {}

    hstring RadioButtonAutomationPeer::GetClassNameCore() { return L"RadioButton"; }

    RadioButtonAutomationPeer::Type RadioButtonAutomationPeer::GetAutomationControlTypeCore() { return Type::RadioButton; }

    RadioButtonAutomationPeer::Object RadioButtonAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
            return pattern == Pattern::SelectionItem ? get_strong().as<Object>() : nullptr;
        }

    RadioButtonAutomationPeer::Provider RadioButtonAutomationPeer::SelectionContainer() { return nullptr; }

    bool RadioButtonAutomationPeer::IsSelected() { return ToggleState() == Automation::ToggleState::On; }

    void RadioButtonAutomationPeer::Select() { Toggle(); }

    void RadioButtonAutomationPeer::AddToSelection() { if (!IsSelected()) throw hresult_error(HRESULT(0x80131509)); }

    void RadioButtonAutomationPeer::RemoveFromSelection() { if (IsSelected()) throw hresult_error(HRESULT(0x80131509)); }
}
