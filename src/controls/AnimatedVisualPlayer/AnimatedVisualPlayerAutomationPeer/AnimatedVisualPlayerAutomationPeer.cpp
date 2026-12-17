// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.AnimatedVisualPlayerAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    AnimatedVisualPlayerAutomationPeer::AnimatedVisualPlayerAutomationPeer(Controls::AnimatedVisualPlayer const& value) { owner = value; }

    AnimatedVisualPlayerAutomationPeer::Type AnimatedVisualPlayerAutomationPeer::GetAutomationControlTypeCore() { return Type::Image; }

    hstring AnimatedVisualPlayerAutomationPeer::GetClassNameCore() { return hstring(name_of<Controls::AnimatedVisualPlayer>()); }
}
