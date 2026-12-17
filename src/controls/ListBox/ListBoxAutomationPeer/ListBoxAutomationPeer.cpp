// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.ListBoxAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ListBoxAutomationPeer::ListBoxAutomationPeer(Controls::ListBox const& value) { owner = value; }

    hstring ListBoxAutomationPeer::GetClassNameCore() { return L"ListBox"; }

    ListBoxAutomationPeer::Type ListBoxAutomationPeer::GetAutomationControlTypeCore() { return Type::List; }

    Peers::ItemAutomationPeer ListBoxAutomationPeer::OnCreateItemAutomationPeer(Object const& item)
    {
            return Peers::ListBoxItemDataAutomationPeer(item, get_strong().as<Peers::ListBoxAutomationPeer>());
        }
}
