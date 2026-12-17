// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewList.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ListViewBase/DragItemsCompletedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    TreeViewList::TreeViewList()
    {
        ChoosingItemContainer([weak = get_weak()](auto const&, Controls::ChoosingItemContainerEventArgs const& args)
        {
            if (auto view = weak.get())
            {
                auto blueprint = view->ItemTemplate();
                if (!blueprint)
                    if (auto selector = view->ItemTemplateSelector()) blueprint = selector.SelectTemplate(args.Item(), view->self());
                if (!blueprint) return;
                Xaml::ElementFactoryGetArgs request;
                request.Data(args.Item());
                request.Parent(view->self());
                auto element = blueprint.as<Xaml::IElementFactory>().GetElement(request);
                if (auto row = element.try_as<RowItem>())
                {
                    args.ItemContainer(row);
                    args.IsContainerPrepared(true);
                }
            }
        });
        ItemClick([weak = get_weak()](auto const&, Controls::ItemClickEventArgs const& args)
        {
            if (auto view = weak.get())
                if (auto owner = view->tree.get()) get_self<TreeView>(owner)->invoke(args.ClickedItem());
        });
        SelectionChanged([weak = get_weak()](auto const&, auto const&)
        {
            if (auto view = weak.get())
                if (auto owner = view->tree.get()) get_self<TreeView>(owner)->from_list(view->selected_indices());
        });
        DragItemsStarting([weak = get_weak()](auto const&, Controls::DragItemsStartingEventArgs const& args)
        {
            auto view = weak.get();
            auto owner = view ? view->tree.get() : nullptr;
            if (!owner || !args.Items().Size()) return;
            auto tree = get_self<TreeView>(owner);
            auto first = tree->find(args.Items().GetAt(0));
            if (!first) return;
            view->dragged.clear();
            view->destination = nullptr;
            auto items = args.Items();
            if (owner.SelectionMode() == TreeViewSelectionMode::Multiple &&
                get_self<TreeViewNode>(first)->selection == TreeViewNode::Selection::Full)
            {
                items.Clear();
                for (auto const& node : owner.SelectedNodes())
                {
                    items.Append(tree->item(node));
                    auto parent = node.Parent();
                    if (!parent || get_self<TreeViewNode>(parent)->selection != TreeViewNode::Selection::Full)
                        view->dragged.emplace_back(node);
                }
            }
            else view->dragged.emplace_back(first);
            tree->start_drag(args);
            if (args.Cancel() || !items.Size()) view->dragged.clear();
            else if (auto row = owner.ContainerFromNode(first).try_as<RowItem>())
                get_self<TreeViewItem>(row)->drag_count_tree(int32_t(items.Size()));
        });
        DragItemsCompleted([weak = get_weak()](auto const&, Controls::DragItemsCompletedEventArgs const& args)
        {
            if (auto view = weak.get()) view->completed(args);
        });
    }

    TreeViewList::Container TreeViewList::GetContainerForItemOverride() { return RowItem{}; }

    void TreeViewList::PrepareContainerForItemOverride(Container const& container, Object const& item)
    {
        ListView::PrepareContainerForItemOverride(container, item);
        if (auto row = container.try_as<RowItem>())
        {
            auto owner = tree.get();
            auto current = owner ? get_self<TreeView>(owner)->at(IndexFromContainer(row)) : nullptr;
            row.AllowDrop(true);
            get_self<TreeViewItem>(row)->bind_node(owner, current);
        }
    }

    void TreeViewList::ClearContainerForItemOverride(Container const& container, Object const& item)
    {
        if (auto row = container.try_as<RowItem>()) get_self<TreeViewItem>(row)->bind_node(nullptr, nullptr);
        ListView::ClearContainerForItemOverride(container, item);
    }

    TreeViewList::Peer TreeViewList::OnCreateAutomationPeer()
    {
        return Automation::Peers::TreeViewListAutomationPeer(self().as<Controls::TreeViewList>());
    }

    void TreeViewList::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using mux::runtime::Key;
        auto owner = tree.get();
        if (owner && !args.Handled() && (GetKeyState(VK_CONTROL) & 0x8000) && args.Key() == Key::A &&
            owner.SelectionMode() == TreeViewSelectionMode::Multiple)
        {
            bool all = owner.RootNodes().Size() != 0;
            for (auto const& root : owner.RootNodes())
                all &= get_self<TreeViewNode>(root)->selection == TreeViewNode::Selection::Full;
            if (all) owner.SelectedNodes().Clear();
            else owner.SelectAll();
            args.Handled(true);
            return;
        }
        ListView::OnKeyDown(args);
    }

    bool TreeViewList::target(Point const& point, bool drop)
    {
        auto owner = tree.get();
        if (drop) destination = nullptr;
        if (!owner || !CanReorderItems() || !AllowDrop() || dragged.empty() ||
            point.X < 0 || point.Y < 0 || point.X > RenderSize().Width || point.Y > RenderSize().Height) return false;
        Node parent{ nullptr }, over{ nullptr };
        uint32_t position{};
        auto y = absolute().Y + point.Y;
        for (size_t i = 0; i < slots.size(); ++i)
        {
            if (!slots[i]) continue;
            auto row = slots[i]->container.get().try_as<RowItem>();
            if (!row) continue;
            auto bounds = node(row).absolute();
            if (y > bounds.Y + bounds.Height) continue;
            if (!row.AllowDrop()) return false;
            auto anchor = get_self<TreeView>(owner)->at(int32_t(i));
            if (!anchor) return false;
            if (y >= bounds.Y + bounds.Height * .25f && y < bounds.Y + bounds.Height * .75f)
            {
                over = parent = anchor;
                position = parent.Children().Size();
            }
            else if (anchor.IsExpanded() && y >= bounds.Y + bounds.Height * .75f) parent = anchor;
            else
            {
                parent = anchor.Parent();
                if (!parent || !parent.Children().IndexOf(anchor, position)) return false;
                if (y >= bounds.Y + bounds.Height * .75f) ++position;
            }
            break;
        }
        if (!parent && owner.RootNodes().Size())
        {
            parent = owner.RootNodes().GetAt(0).Parent();
            position = owner.RootNodes().Size();
        }
        if (!parent) return false;
        for (auto current = parent; current; current = current.Parent())
            for (auto const& moving : dragged) if (moving.get() == current) return false;
        if (hovered.get() != over)
        {
            hovered = over;
            if (timer) timer.Stop();
            if (over && !over.IsExpanded() && over.HasChildren() && DispatcherQueue())
            {
                timer = DispatcherQueue().CreateTimer();
                timer.Interval(std::chrono::seconds(1));
                timer.IsRepeating(false);
                timer.Tick([weak = get_weak()](auto const&, auto const&)
                {
                    if (auto view = weak.get(); view && view->IsDragSource())
                        if (auto node = view->hovered.get()) node.IsExpanded(true);
                });
                timer.Start();
            }
        }
        if (drop)
        {
            destination = parent;
            destinationIndex = position;
        }
        return true;
    }

    void TreeViewList::OnPointerMoved(Input::PointerRoutedEventArgs const& args)
    {
        ListView::OnPointerMoved(args);
        if (IsDragSource()) target(args.GetCurrentPoint(self()).Position(), false);
    }

    void TreeViewList::OnPointerReleased(Input::PointerRoutedEventArgs const& args)
    {
        if (!IsDragSource() || !tree.get()) { ListView::OnPointerReleased(args); return; }
        target(args.GetCurrentPoint(self()).Position(), true);
        // End the flat ListView drag without replacing the flat vector.
        // completed() inserts the dragged subtrees into their new parent.
        ListView::OnPointerCanceled(args);
        ReleasePointerCapture(args.Pointer());
        args.Handled(true);
    }

    void TreeViewList::OnDragOver(Xaml::DragEventArgs const& args)
    {
        if (!tree.get()) { ListView::OnDragOver(args); return; }
        if (!IsDragSource()) return;
        args.AcceptedOperation(target(args.GetPosition(self()), false) ? Operation::Move : Operation::None);
        args.Handled(true);
    }

    void TreeViewList::OnDrop(Xaml::DragEventArgs const& args)
    {
        if (!IsDragSource() || !tree.get()) { ListView::OnDrop(args); return; }
        bool valid = target(args.GetPosition(self()), true);
        ListView::OnPointerCanceled(nullptr);
        args.AcceptedOperation(valid ? Operation::Move : Operation::None);
        args.Handled(true);
    }

    void TreeViewList::completed(Controls::DragItemsCompletedEventArgs const& args)
    {
        if (timer) timer.Stop();
        hovered = nullptr;
        auto owner = tree.get();
        if (!owner) return;
        auto impl = get_self<TreeView>(owner);
        auto parent = destination.get();
        destination = nullptr;
        TreeView::List nodes;
        for (auto const& value : dragged)
            if (auto node = value.get()) nodes.push_back(node);
        dragged.clear();
        for (auto const& value : args.Items())
            if (auto row = owner.ContainerFromItem(value).try_as<RowItem>()) get_self<TreeViewItem>(row)->drag_count_tree(0);
        if (parent && impl->move(nodes, parent, destinationIndex))
        {
            auto moved = make_self<DragItemsCompletedEventArgs>(args.Items(), Operation::Move);
            impl->end_drag(moved.as<Controls::DragItemsCompletedEventArgs>());
        }
        else impl->end_drag(args);
    }

    bool TreeViewList::IsItemItsOwnContainerOverride(Object const& value) { return !!value.try_as<RowItem>(); }

    void TreeViewList::sync(Indices indices) { apply_selection(std::move(indices)); }
}
