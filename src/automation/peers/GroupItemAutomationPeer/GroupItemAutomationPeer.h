// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.GroupItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct GroupItemAutomationPeer : generated::GroupItemAutomationPeerT<GroupItemAutomationPeer>
    {
        explicit GroupItemAutomationPeer(Controls::GroupItem const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        collections::IVector<Peer> GetChildrenCore() override;
    };
}
