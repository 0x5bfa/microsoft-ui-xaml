// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.GridViewAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    GridViewAutomationPeer::GridViewAutomationPeer(Controls::GridView const& value) { owner = value; }

    hstring GridViewAutomationPeer::GetClassNameCore() { return L"GridView"; }

    GridViewAutomationPeer::Type GridViewAutomationPeer::GetAutomationControlTypeCore() { return Type::List; }

    Peers::ItemAutomationPeer GridViewAutomationPeer::OnCreateItemAutomationPeer(Object const& item)
    {
            return Peers::GridViewItemDataAutomationPeer(item, get_strong().as<Peers::GridViewAutomationPeer>());
        }
}
