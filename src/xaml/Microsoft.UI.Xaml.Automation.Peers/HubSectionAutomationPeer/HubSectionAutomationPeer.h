// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.HubSectionAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct HubSectionAutomationPeer : generated::HubSectionAutomationPeerT<HubSectionAutomationPeer>
    {
        explicit HubSectionAutomationPeer(Controls::HubSection const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        hstring GetNameCore() override;
        collections::IVector<Peer> GetChildrenCore() override;
        Object GetPatternCore(Pattern const&) override;
        void ScrollIntoView();
    };
}
