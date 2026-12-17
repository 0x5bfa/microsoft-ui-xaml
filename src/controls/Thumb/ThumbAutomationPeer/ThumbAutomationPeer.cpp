// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Peers.ThumbAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    ThumbAutomationPeer::ThumbAutomationPeer(Controls::Primitives::Thumb const& value) { owner = value; }

    hstring ThumbAutomationPeer::GetClassNameCore() { return L"Thumb"; }

    ThumbAutomationPeer::Type ThumbAutomationPeer::GetAutomationControlTypeCore() { return Type::Thumb; }
}
