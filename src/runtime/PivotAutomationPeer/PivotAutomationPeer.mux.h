// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.PivotAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct PivotAutomationPeer : generated::PivotAutomationPeerT<PivotAutomationPeer>
    {
        explicit PivotAutomationPeer(Controls::Pivot const& value) { owner = value; }
        Type GetAutomationControlTypeCore() override { return Type::Tab; }
        Object GetPatternCore(Pattern const&) override;
        bool CanSelectMultiple() { return false; }
        bool IsSelectionRequired() { return true; }
        com_array<Provider> GetSelection();
        bool VerticallyScrollable() { return false; }
        bool HorizontallyScrollable();
        double VerticalScrollPercent() { return -1; }
        double VerticalViewSize() { return 100; }
        double HorizontalViewSize();
        double HorizontalScrollPercent();
        void Scroll(Automation::ScrollAmount, Automation::ScrollAmount);
        void SetScrollPercent(double, double);
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const&) override;
    };
}
