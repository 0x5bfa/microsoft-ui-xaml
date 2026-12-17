// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.GridViewAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct GridViewAutomationPeer : generated::GridViewAutomationPeerT<GridViewAutomationPeer>
    {
        explicit GridViewAutomationPeer(Controls::GridView const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"GridView"; }
        Type GetAutomationControlTypeCore() override { return Type::List; }
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const& item) override
        {
            return Peers::GridViewItemDataAutomationPeer(item, get_strong().as<Peers::GridViewAutomationPeer>());
        }
    };
}
