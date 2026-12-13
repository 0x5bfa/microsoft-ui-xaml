// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ListViewHeaderItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListViewHeaderItemAutomationPeer : generated::ListViewHeaderItemAutomationPeerT<ListViewHeaderItemAutomationPeer>
    {
        explicit ListViewHeaderItemAutomationPeer(Controls::ListViewHeaderItem const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"ListViewHeaderItem"; }
    };
}
