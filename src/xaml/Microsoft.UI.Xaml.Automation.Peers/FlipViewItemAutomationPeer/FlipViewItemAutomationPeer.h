// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.FlipViewItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct FlipViewItemAutomationPeer : generated::FlipViewItemAutomationPeerT<FlipViewItemAutomationPeer>
    {
        explicit FlipViewItemAutomationPeer(Controls::FlipViewItem const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"FlipViewItem"; }
        Type GetAutomationControlTypeCore() override { return Type::ListItem; }
    };
}
