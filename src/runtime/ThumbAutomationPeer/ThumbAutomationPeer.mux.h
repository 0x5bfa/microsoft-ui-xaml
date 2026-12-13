// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ThumbAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ThumbAutomationPeer : generated::ThumbAutomationPeerT<ThumbAutomationPeer>
    {
        explicit ThumbAutomationPeer(Controls::Primitives::Thumb const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"Thumb"; }
        Type GetAutomationControlTypeCore() override { return Type::Thumb; }
    };
}
