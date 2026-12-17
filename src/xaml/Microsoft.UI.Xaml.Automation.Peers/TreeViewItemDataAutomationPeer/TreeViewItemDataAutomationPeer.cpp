// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TREEVIEWITEMAUTOMATIONPEER)
    Peers::TreeViewItemAutomationPeer TreeViewItemDataAutomationPeer::row_peer()
    {
        if (auto parent = ItemsControlAutomationPeer())
            if (auto list = parent.Owner().try_as<Controls::TreeViewList>())
                if (auto row = list.ContainerFromItem(Item()).try_as<Controls::TreeViewItem>())
                    if (auto peer = Peers::FrameworkElementAutomationPeer::CreatePeerForElement(row).try_as<Peers::TreeViewItemAutomationPeer>())
                        return peer;
        throw hresult_error(HRESULT(0x80040200));
    }

    Controls::TreeViewNode TreeViewItemDataAutomationPeer::node()
    {
        if (auto parent = ItemsControlAutomationPeer())
            if (auto list = parent.Owner().try_as<Controls::TreeViewList>())
                if (auto control = get_self<Controls::implementation::TreeViewList>(list)->tree.get())
                    return get_self<Controls::implementation::TreeView>(control)->find(Item());
        return nullptr;
    }

    AutomationPeer::Object TreeViewItemDataAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::ExpandCollapse) return get_strong().as<Automation::Provider::IExpandCollapseProvider>();
        if (pattern == Pattern::SelectionItem || pattern == Pattern::Invoke)
            if (auto row = owner.get())
                if (auto peer = Peers::FrameworkElementAutomationPeer::CreatePeerForElement(row)) return peer.GetPattern(pattern);
        return ItemAutomationPeer::GetPatternCore(pattern);
    }

    int32_t TreeViewItemDataAutomationPeer::GetPositionInSetCore() { return position(node()); }
    int32_t TreeViewItemDataAutomationPeer::GetSizeOfSetCore() { return size_of_set(node()); }
    int32_t TreeViewItemDataAutomationPeer::GetLevelCore() { return level(node()); }
    Automation::ExpandCollapseState TreeViewItemDataAutomationPeer::ExpandCollapseState() { return row_peer().ExpandCollapseState(); }
    void TreeViewItemDataAutomationPeer::Expand() { row_peer().Expand(); }
    void TreeViewItemDataAutomationPeer::Collapse() { row_peer().Collapse(); }
#else
#include "Automation.Peers.TreeViewItemDataAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    TreeViewItemDataAutomationPeer::TreeViewItemDataAutomationPeer(Object const& value, Peers::TreeViewListAutomationPeer const& parent)
    {
            initialize_item(value, parent);
        }

    TreeViewItemDataAutomationPeer::Type TreeViewItemDataAutomationPeer::GetAutomationControlTypeCore() { return Type::TreeItem; }

    hstring TreeViewItemDataAutomationPeer::GetClassNameCore() { return L"Microsoft.UI.Xaml.Controls.TreeViewItem"; }
}
#endif
