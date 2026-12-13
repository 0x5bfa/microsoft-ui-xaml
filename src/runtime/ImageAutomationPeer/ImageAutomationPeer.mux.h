// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ImageAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ImageAutomationPeer : generated::ImageAutomationPeerT<ImageAutomationPeer>
    {
        explicit ImageAutomationPeer(Controls::Image const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Image; }
    };
}
