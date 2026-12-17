// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ButtonBaseAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ButtonBaseAutomationPeer : generated::ButtonBaseAutomationPeerT<ButtonBaseAutomationPeer>
    {
        ButtonBaseAutomationPeer() = default;
        explicit ButtonBaseAutomationPeer(Controls::Primitives::ButtonBase const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Button; }
    };
}
