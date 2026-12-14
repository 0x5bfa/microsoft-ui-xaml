// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Automation.Peers.TreeViewItemAutomationPeer.g.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/ListViewItemAutomationPeer/ListViewItemAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    struct TreeViewItemAutomationPeer : TreeViewItemAutomationPeerT<TreeViewItemAutomationPeer, ListViewItemAutomationPeer,
        Automation::Provider::ISelectionItemProvider>
    {
        using Base = TreeViewItemAutomationPeerT<TreeViewItemAutomationPeer, ListViewItemAutomationPeer,
            Automation::Provider::ISelectionItemProvider>;
        explicit TreeViewItemAutomationPeer(Controls::TreeViewItem const& value) : Base(value) {}
        Object GetPatternCore(Pattern const&) override;
        Type GetAutomationControlTypeCore() override { return Type::TreeItem; }
        hstring GetClassNameCore() override { return L"Microsoft.UI.Xaml.Controls.TreeViewItem"; }
        hstring GetNameCore() override;
        int32_t GetPositionInSetCore() override;
        int32_t GetSizeOfSetCore() override;
        int32_t GetLevelCore() override;
        void SetFocusCore() override;
        Automation::ExpandCollapseState ExpandCollapseState();
        void Collapse();
        void Expand();
        bool IsSelected();
        Provider SelectionContainer();
        void AddToSelection() { Select(); }
        void Select();
        void RemoveFromSelection();
    private:
        Controls::TreeViewNode node();
        Controls::TreeView tree();
    };
}
