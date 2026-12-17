// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.ListBoxItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct ListBoxItemAutomationPeer : generated::ListBoxItemAutomationPeerT<ListBoxItemAutomationPeer>
    {
        explicit ListBoxItemAutomationPeer(Controls::ListBoxItem const& value) { owner = value; }
        hstring GetClassNameCore() override { return L"ListBoxItem"; }
        Type GetAutomationControlTypeCore() override { return Type::ListItem; }
    };
}
