// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/TreeViewItemAutomationPeer/TreeViewItemAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/TreeViewListAutomationPeer/TreeViewListAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/TreeViewItemDataAutomationPeer/TreeViewItemDataAutomationPeer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewList.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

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

#define WINUI_XAML_TREEVIEWITEMAUTOMATIONPEER
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/TreeViewListAutomationPeer/TreeViewListAutomationPeer.cpp"
#undef WINUI_XAML_TREEVIEWITEMAUTOMATIONPEER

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

#define WINUI_XAML_TREEVIEWITEMAUTOMATIONPEER
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/TreeViewItemDataAutomationPeer/TreeViewItemDataAutomationPeer.cpp"
#undef WINUI_XAML_TREEVIEWITEMAUTOMATIONPEER

    TreeViewItemAutomationPeer::TreeViewItemAutomationPeer(Controls::TreeViewItem const& value) : Base(value) {}

    TreeViewItemAutomationPeer::Type TreeViewItemAutomationPeer::GetAutomationControlTypeCore() { return Type::TreeItem; }

    hstring TreeViewItemAutomationPeer::GetClassNameCore() { return L"Microsoft.UI.Xaml.Controls.TreeViewItem"; }

    void TreeViewItemAutomationPeer::AddToSelection() { Select(); }
}
