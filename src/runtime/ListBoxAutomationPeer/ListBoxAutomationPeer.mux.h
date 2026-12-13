// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ListBoxAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListBoxAutomationPeer : generated::ListBoxAutomationPeerT<ListBoxAutomationPeer>
    {
        explicit ListBoxAutomationPeer(Controls::ListBox const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"ListBox"; }
        Type GetAutomationControlTypeCore() override { return Type::List; }
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const& item) override
        {
            return Peers::ListBoxItemDataAutomationPeer(item, get_strong().as<Peers::ListBoxAutomationPeer>());
        }
    };
}
