// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.PivotAutomationPeer.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct PivotAutomationPeer : generated::PivotAutomationPeerT<PivotAutomationPeer>
    {
        explicit PivotAutomationPeer(Controls::Pivot const& value);
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const&) override;
        bool CanSelectMultiple();
        bool IsSelectionRequired();
        com_array<Provider> GetSelection();
        bool VerticallyScrollable();
        bool HorizontallyScrollable();
        double VerticalScrollPercent();
        double VerticalViewSize();
        double HorizontalViewSize();
        double HorizontalScrollPercent();
        void Scroll(Automation::ScrollAmount, Automation::ScrollAmount);
        void SetScrollPercent(double, double);
        Peers::ItemAutomationPeer OnCreateItemAutomationPeer(Object const&) override;
    };
}
