// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.SelectorAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct SelectorAutomationPeer : generated::SelectorAutomationPeerT<SelectorAutomationPeer>
    {
        SelectorAutomationPeer() = default;
        explicit SelectorAutomationPeer(Controls::Primitives::Selector const& value) { owner = value; }
        Object GetPatternCore(Pattern const&) override;
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const&) override;
        bool CanSelectMultiple();
        virtual bool IsSelectionRequired() { return false; }
        com_array<Provider> GetSelection();
        void selection_events(Controls::SelectionChangedEventArgs const&);
    };
}
