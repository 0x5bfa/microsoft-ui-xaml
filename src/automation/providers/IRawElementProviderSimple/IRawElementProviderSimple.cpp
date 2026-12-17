// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Automation.Provider.IRawElementProviderSimple.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Provider::implementation
{
    IRawElementProviderSimple::IRawElementProviderSimple(Peers::AutomationPeer const& value) { peer.set(value); }
}
