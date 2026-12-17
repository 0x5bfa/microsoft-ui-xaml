// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.ButtonBaseAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ButtonBaseAutomationPeer::ButtonBaseAutomationPeer(Controls::Primitives::ButtonBase const& value) { owner = value; }

    ButtonBaseAutomationPeer::Type ButtonBaseAutomationPeer::GetAutomationControlTypeCore() { return Type::Button; }
}
