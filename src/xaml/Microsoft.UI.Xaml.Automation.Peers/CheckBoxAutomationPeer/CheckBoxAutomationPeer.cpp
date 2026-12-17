// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.CheckBoxAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    CheckBoxAutomationPeer::CheckBoxAutomationPeer(Controls::CheckBox const& value) : PeerBase(value) {}

    hstring CheckBoxAutomationPeer::GetClassNameCore() { return L"CheckBox"; }

    CheckBoxAutomationPeer::Type CheckBoxAutomationPeer::GetAutomationControlTypeCore() { return Type::CheckBox; }
}
