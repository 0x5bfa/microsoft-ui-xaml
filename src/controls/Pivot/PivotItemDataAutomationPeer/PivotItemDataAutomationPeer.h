// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.PivotItemDataAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct PivotItemDataAutomationPeer : generated::PivotItemDataAutomationPeerT<PivotItemDataAutomationPeer>
    {
        PivotItemDataAutomationPeer(Object const& item, Peers::PivotAutomationPeer const& parent);
        Type GetAutomationControlTypeCore() override;
        hstring GetNameCore() override;
        void Realize() override;
        Object GetPatternCore(Pattern const&) override;
        bool IsSelected();
        Provider SelectionContainer();
        void Select();
        void AddToSelection();
        void RemoveFromSelection();
        void ScrollIntoView();
    };
}
