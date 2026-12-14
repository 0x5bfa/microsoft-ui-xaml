// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.PivotItemAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct PivotItemAutomationPeer : generated::PivotItemAutomationPeerT<PivotItemAutomationPeer>
    {
        explicit PivotItemAutomationPeer(Controls::PivotItem const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::TabItem; }
        hstring GetClassNameCore() override { return L"PivotItem"; }
    };
}
