// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Provider.IRawElementProviderSimple.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Provider::implementation
{
    struct IRawElementProviderSimple : generated::IRawElementProviderSimpleT<IRawElementProviderSimple>
    {
        explicit IRawElementProviderSimple(Peers::AutomationPeer const& value) { peer.set(value); }
        mux::runtime::tracker_ref<Peers::AutomationPeer> peer{ tracking };
    };
}
