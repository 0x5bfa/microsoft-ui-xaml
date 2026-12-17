// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ListViewAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListViewAutomationPeer : generated::ListViewAutomationPeerT<ListViewAutomationPeer>
    {
        explicit ListViewAutomationPeer(Controls::ListView const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const& item) override;
    };
}
