// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.ListViewAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ListViewAutomationPeer::ListViewAutomationPeer(Controls::ListView const& value) { owner = value; }

    hstring ListViewAutomationPeer::GetClassNameCore() { return L"ListView"; }

    ListViewAutomationPeer::Type ListViewAutomationPeer::GetAutomationControlTypeCore() { return Type::List; }

    Peers::ItemAutomationPeer ListViewAutomationPeer::OnCreateItemAutomationPeer(Object const& item)
    {
            return Peers::ListViewItemDataAutomationPeer(item, get_strong().as<Peers::ListViewAutomationPeer>());
        }
}
