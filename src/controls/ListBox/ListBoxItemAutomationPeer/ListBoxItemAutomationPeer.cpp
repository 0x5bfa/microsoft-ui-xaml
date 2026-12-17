// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.ListBoxItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ListBoxItemAutomationPeer::ListBoxItemAutomationPeer(Controls::ListBoxItem const& value) { owner = value; }

    hstring ListBoxItemAutomationPeer::GetClassNameCore() { return L"ListBoxItem"; }

    ListBoxItemAutomationPeer::Type ListBoxItemAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }
}
