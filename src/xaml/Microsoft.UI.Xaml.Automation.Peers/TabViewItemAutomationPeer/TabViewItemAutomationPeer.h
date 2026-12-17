// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.TabViewItemAutomationPeer.g.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/ListViewItemAutomationPeer/ListViewItemAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct TabViewItemAutomationPeer : TabViewItemAutomationPeerT<TabViewItemAutomationPeer, ListViewItemAutomationPeer,
        Automation::Provider::ISelectionItemProvider, Automation::Provider::IDragProvider>
    {
        using Base = TabViewItemAutomationPeerT<TabViewItemAutomationPeer, ListViewItemAutomationPeer,
            Automation::Provider::ISelectionItemProvider, Automation::Provider::IDragProvider>;
        explicit TabViewItemAutomationPeer(Controls::TabViewItem const& value);
        hstring GetClassNameCore() override;
        Type GetAutomationControlTypeCore() override;
        Object GetPatternCore(Pattern const&) override;
        hstring GetNameCore() override;
        bool IsSelected();
        Provider SelectionContainer();
        void AddToSelection();
        void Select();
        void RemoveFromSelection();
        bool IsGrabbed();
        hstring DropEffect();
        com_array<hstring> DropEffects();
        com_array<Provider> GetGrabbedItems();
    private:
        Automation::Provider::IDragProvider drag();
    };
}
