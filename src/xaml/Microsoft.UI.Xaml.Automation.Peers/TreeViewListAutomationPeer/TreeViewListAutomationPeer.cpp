// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TREEVIEWITEMAUTOMATIONPEER)
    AutomationPeer::Object TreeViewListAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (auto list = Owner().try_as<Controls::TreeViewList>())
        {
            if (pattern == Pattern::DropTarget) return make<TreeDropTarget>(list);
            if (pattern == Pattern::Selection)
                if (auto tree = get_self<Controls::implementation::TreeViewList>(list)->tree.get();
                    tree && tree.SelectionMode() == Controls::TreeViewSelectionMode::Multiple) return make<TreeSelection>();
        }
        return ListViewAutomationPeer::GetPatternCore(pattern);
    }
#else
#include "Automation.Peers.TreeViewListAutomationPeer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    TreeViewListAutomationPeer::TreeViewListAutomationPeer(Controls::TreeViewList const& value) : Base(value) {}

    TreeViewListAutomationPeer::Type TreeViewListAutomationPeer::GetAutomationControlTypeCore() { return Type::Tree; }

    hstring TreeViewListAutomationPeer::GetClassNameCore() { return L"TreeViewList"; }

    Peers::ItemAutomationPeer TreeViewListAutomationPeer::OnCreateItemAutomationPeer(Object const& item)
    {
            return Peers::TreeViewItemDataAutomationPeer(item, get_strong().as<Peers::TreeViewListAutomationPeer>());
        }
}
#endif
