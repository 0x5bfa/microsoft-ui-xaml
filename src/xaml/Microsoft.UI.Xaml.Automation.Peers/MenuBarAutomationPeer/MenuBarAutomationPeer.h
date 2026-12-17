// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.MenuBarAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct MenuBarAutomationPeer : generated::MenuBarAutomationPeerT<MenuBarAutomationPeer>
    {
        explicit MenuBarAutomationPeer(Controls::MenuBar const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::MenuBar; }
        collections::IVector<Peer> GetChildrenCore() override;
    };
}
