// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.ListViewHeaderItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ListViewHeaderItemAutomationPeer::ListViewHeaderItemAutomationPeer(Controls::ListViewHeaderItem const& value) { owner = value; }

    hstring ListViewHeaderItemAutomationPeer::GetClassNameCore() { return L"ListViewHeaderItem"; }
}
