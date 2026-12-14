// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/TreeViewItemAutomationPeer/TreeViewItemAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/TreeViewListAutomationPeer/TreeViewListAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/TreeViewItemDataAutomationPeer/TreeViewItemDataAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TreeView/TreeView.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TreeViewItem/TreeViewItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TreeViewList/TreeViewList.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    namespace
    {
        int32_t position(Controls::TreeViewNode const& node)
        {
            uint32_t index{};
            return node && node.Parent() && node.Parent().Children().IndexOf(node, index) ? int32_t(index + 1) : 0;
        }

        int32_t size_of_set(Controls::TreeViewNode const& node)
        {
            return node && node.Parent() ? int32_t(node.Parent().Children().Size()) : 0;
        }

        int32_t level(Controls::TreeViewNode const& node) { return node ? node.Depth() + 1 : -1; }
    }

    struct TreeSelection : implements<TreeSelection, Automation::Provider::ISelectionProvider>
    {
        bool CanSelectMultiple() { return true; }
        bool IsSelectionRequired() { return false; }
        com_array<AutomationPeer::Provider> GetSelection()
        {
            // Match the TreeView contract. A flat list cannot expose the full
            // selection when some of the selected subtrees are collapsed.
            return {};
        }
    };

    struct TreeDropTarget : implements<TreeDropTarget, Automation::Provider::IDropTargetProvider>
    {
        explicit TreeDropTarget(Controls::TreeViewList const& view) : list(view) {}
        hstring DropEffect()
        {
            if (auto view = list.get(); view && view.IsDragSource())
                return get_self<Controls::implementation::TreeViewList>(view)->drop_effect();
            return {};
        }
        com_array<hstring> DropEffects()
        {
            // The original provider reports UIA's unsupported-property HRESULT
            // for the plural property outside a drag.
            auto effect = DropEffect();
            if (effect.empty()) throw hresult_error(E_NOTIMPL, L"There is no active tree drag.");
            return { effect };
        }
        weak_ref<Controls::TreeViewList> list;
    };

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

    Controls::TreeView TreeViewItemAutomationPeer::tree()
    {
        auto item = Owner().try_as<Controls::TreeViewItem>();
        return item ? get_self<Controls::implementation::TreeViewItem>(item)->tree.get() : nullptr;
    }

    Controls::TreeViewNode TreeViewItemAutomationPeer::node()
    {
        auto control = tree();
        return control ? control.NodeFromContainer(Owner()) : nullptr;
    }

    AutomationPeer::Object TreeViewItemAutomationPeer::GetPatternCore(Pattern const& pattern)
    {
        if (pattern == Pattern::ExpandCollapse) return get_strong().as<Automation::Provider::IExpandCollapseProvider>();
        if (pattern == Pattern::SelectionItem)
        {
            auto control = tree();
            if (control && control.SelectionMode() != Controls::TreeViewSelectionMode::None)
                return get_strong().as<Automation::Provider::ISelectionItemProvider>();
            return nullptr;
        }
        // The list invoke provider already activates the item with keyboard focus.
        return ListViewItemAutomationPeer::GetPatternCore(pattern);
    }

    void TreeViewItemAutomationPeer::SetFocusCore()
    {
        ListViewItemAutomationPeer::SetFocusCore();
        if (auto item = Owner(); item && item.FocusState() != Xaml::FocusState::Unfocused)
            get_self<Xaml::implementation::UIElement>(item)->set_focus(Xaml::FocusState::Keyboard, false);
    }

    hstring TreeViewItemAutomationPeer::GetNameCore()
    {
        auto name = ListViewItemAutomationPeer::GetNameCore();
        if (auto target = node(); target && name.empty()) name = mux::runtime::item_text(target.Content());
        return name.empty() ? hstring{ L"TreeViewNode" } : name;
    }

    int32_t TreeViewItemAutomationPeer::GetPositionInSetCore() { return position(node()); }
    int32_t TreeViewItemAutomationPeer::GetSizeOfSetCore() { return size_of_set(node()); }
    int32_t TreeViewItemAutomationPeer::GetLevelCore() { return level(node()); }

    Automation::ExpandCollapseState TreeViewItemAutomationPeer::ExpandCollapseState()
    {
        using State = Automation::ExpandCollapseState;
        auto target = node();
        if (!target || !target.HasChildren()) return State::LeafNode;
        return target.IsExpanded() ? State::Expanded : State::Collapsed;
    }

    void TreeViewItemAutomationPeer::Expand() { if (auto value = node()) value.IsExpanded(true); }
    void TreeViewItemAutomationPeer::Collapse() { if (auto value = node()) value.IsExpanded(false); }

    bool TreeViewItemAutomationPeer::IsSelected()
    {
        auto value = node();
        using Impl = Controls::implementation::TreeViewNode;
        return value && get_self<Impl>(value)->selection == Impl::Selection::Full;
    }

    AutomationPeer::Provider TreeViewItemAutomationPeer::SelectionContainer()
    {
        if (auto item = Owner())
            if (auto list = Controls::ItemsControl::ItemsControlFromItemContainer(item))
                if (auto peer = CreatePeerForElement(list)) return ProviderFromPeer(peer);
        return nullptr;
    }

    void TreeViewItemAutomationPeer::Select()
    {
        if (auto control = tree()) get_self<Controls::implementation::TreeView>(control)->select(node(), true);
    }

    void TreeViewItemAutomationPeer::RemoveFromSelection()
    {
        if (auto control = tree()) get_self<Controls::implementation::TreeView>(control)->select(node(), false);
    }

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
}
