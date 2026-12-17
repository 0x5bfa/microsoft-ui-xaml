// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.GridViewHeaderItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    GridViewHeaderItemAutomationPeer::GridViewHeaderItemAutomationPeer(Controls::GridViewHeaderItem const& value) { owner = value; }

    hstring GridViewHeaderItemAutomationPeer::GetClassNameCore() { return L"GridViewHeaderItem"; }
}
