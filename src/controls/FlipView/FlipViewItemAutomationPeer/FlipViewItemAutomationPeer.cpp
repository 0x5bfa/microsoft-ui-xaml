// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.FlipViewItemAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    FlipViewItemAutomationPeer::FlipViewItemAutomationPeer(Controls::FlipViewItem const& value) { owner = value; }

    hstring FlipViewItemAutomationPeer::GetClassNameCore() { return L"FlipViewItem"; }

    FlipViewItemAutomationPeer::Type FlipViewItemAutomationPeer::GetAutomationControlTypeCore() { return Type::ListItem; }
}
