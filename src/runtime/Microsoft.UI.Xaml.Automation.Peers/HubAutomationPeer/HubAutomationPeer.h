// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.HubAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct HubAutomationPeer : generated::HubAutomationPeerT<HubAutomationPeer>
    {
        explicit HubAutomationPeer(Controls::Hub const& value)
        {
            if (!value) throw hresult_invalid_argument();
            owner = value;
        }
        Type GetAutomationControlTypeCore() override { return Type::Group; }
        hstring GetClassNameCore() override { return L"Hub"; }
        hstring GetNameCore() override;
        collections::IVector<Peer> GetChildrenCore() override;
        Object GetPatternCore(Pattern const&) override;
    };
}
