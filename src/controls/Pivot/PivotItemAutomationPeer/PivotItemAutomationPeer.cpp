// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.PivotItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    PivotItemAutomationPeer::PivotItemAutomationPeer(Controls::PivotItem const& value) { owner = value; }

    PivotItemAutomationPeer::Type PivotItemAutomationPeer::GetAutomationControlTypeCore() { return Type::TabItem; }

    hstring PivotItemAutomationPeer::GetClassNameCore() { return L"PivotItem"; }
}
