// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.TabViewItemAutomationPeer.g.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ListViewItemAutomationPeer/ListViewItemAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct TabViewItemAutomationPeer : TabViewItemAutomationPeerT<TabViewItemAutomationPeer, ListViewItemAutomationPeer,
        Automation::Provider::ISelectionItemProvider, Automation::Provider::IDragProvider>
    {
        using Base = TabViewItemAutomationPeerT<TabViewItemAutomationPeer, ListViewItemAutomationPeer,
            Automation::Provider::ISelectionItemProvider, Automation::Provider::IDragProvider>;
        explicit TabViewItemAutomationPeer(Controls::TabViewItem const& value) : Base(value) {}
        hstring GetClassNameCore() override { return L"Microsoft.UI.Xaml.Controls.TabViewItem"; }
        Type GetAutomationControlTypeCore() override { return Type::TabItem; }
        Object GetPatternCore(Pattern const&) override;
        hstring GetNameCore() override;
        bool IsSelected();
        Provider SelectionContainer();
        void AddToSelection() { Select(); }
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
