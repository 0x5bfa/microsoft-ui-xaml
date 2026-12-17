// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.AutoSuggestBoxAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct AutoSuggestBoxAutomationPeer : generated::AutoSuggestBoxAutomationPeerT<AutoSuggestBoxAutomationPeer>
    {
        explicit AutoSuggestBoxAutomationPeer(Controls::AutoSuggestBox const& value);
        Type GetAutomationControlTypeCore() override;
        hstring GetClassNameCore() override;
        Object GetPatternCore(Pattern const& kind) override;
        collections::IVectorView<Peer> GetControlledPeersCore() override;
        void Invoke();
    };
}
