// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewList.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewExpandingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewCollapsedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewItemInvokedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewDragItemsStartingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewDragItemsCompletedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TreeView/TreeViewSelectionChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        template<class Args> using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::TreeView, Args>;
        struct Flag
        {
            bool& flag;
            bool previous;
            explicit Flag(bool& value) : flag(value), previous(std::exchange(value, true)) {}
            ~Flag() { flag = previous; }
        };

    }

    TreeView::TreeView()
    {
        initialize(AllowDropDescriptor, box_value(true));
        initialize(IsTabStopDescriptor, box_value(false));
        Media::Animation::TransitionCollection transitions;
        transitions.Append(Media::Animation::ContentThemeTransition{});
        transitions.Append(Media::Animation::ReorderThemeTransition{});
        Media::Animation::EntranceThemeTransition entrance;
        entrance.IsStaggeringEnabled(false);
        transitions.Append(entrance);
        initialize(ItemContainerTransitionsDescriptor, transitions);
    }

    TreeView::Node TreeView::origin()
    {
        if (!root.get())
        {
            Node node;
            node.IsExpanded(true);
            get_self<TreeViewNode>(node)->onChange = [weak = get_weak()](Node const& sender, auto kind)
            {
                if (auto owner = weak.get()) owner->node_changed(sender, kind);
            };
            root.set(node);
        }
        return root.get();
    }

    TreeView::List TreeView::all_nodes(bool visibleOnly)
    {
        List result;
        auto visit = [&](auto&& recurse, Node const& parent) -> void
        {
            for (auto const& child : parent.Children())
            {
                result.push_back(child);
                if (child.HasChildren() && (!visibleOnly || child.IsExpanded())) recurse(recurse, child);
            }
        };
        visit(visit, origin());
        return result;
    }

    TreeView::Object TreeView::item(Node const& node)
    {
        if (!node) return nullptr;
        return ItemsSource() ? node.Content() : node.as<Object>();
    }

    TreeView::Node TreeView::find(Object const& value, bool visibleFirst)
    {
        if (!value) return nullptr;
        if (!ItemsSource()) return value.try_as<Node>();
        if (visibleFirst)
            for (auto const& row : visible)
                if (auto node = row.get(); node && mux::runtime::same_item(node.Content(), value)) return node;
        for (auto const& node : all_nodes(false))
            if (mux::runtime::same_item(node.Content(), value)) return node;
        return nullptr;
    }

    TreeView::Node TreeView::at(int32_t pos)
    {
        return pos >= 0 && size_t(pos) < visible.size() ? visible[pos].get() : nullptr;
    }

    int32_t TreeView::index(Node const& node)
    {
        if (node)
            for (size_t i = 0; i < visible.size(); ++i)
                if (visible[i].get() == node) return int32_t(i);
        return -1;
    }

    TreeView::Node TreeView::NodeFromContainer(Container const& container)
    {
        auto view = list.get();
        return view ? at(view.IndexFromContainer(container)) : nullptr;
    }

    TreeView::Container TreeView::ContainerFromNode(Node const& node)
    {
        auto view = list.get();
        return view ? view.ContainerFromIndex(index(node)) : nullptr;
    }

    TreeView::Object TreeView::ItemFromContainer(Container const& container)
    {
        return item(NodeFromContainer(container));
    }

    TreeView::Container TreeView::ContainerFromItem(Object const& value)
    {
        auto view = list.get();
        return view ? view.ContainerFromItem(value) : nullptr;
    }

    TreeView::Visual TreeView::default_content()
    {
        Controls::TreeViewList view;
        view.Name(L"ListControl");
        template_binding(view, BackgroundProperty(), BackgroundProperty());
        template_binding(view, Controls::ItemsControl::ItemTemplateProperty(), ItemTemplateProperty());
        template_binding(view, Controls::ItemsControl::ItemTemplateSelectorProperty(), ItemTemplateSelectorProperty());
        template_binding(view, Controls::ItemsControl::ItemContainerStyleProperty(), ItemContainerStyleProperty());
        template_binding(view, Controls::ItemsControl::ItemContainerStyleSelectorProperty(), ItemContainerStyleSelectorProperty());
        template_binding(view, Controls::ItemsControl::ItemContainerTransitionsProperty(), ItemContainerTransitionsProperty());
        return view;
    }

    void TreeView::OnApplyTemplate()
    {
        Control::OnApplyTemplate();
        if (auto old = list.get()) get_self<TreeViewList>(old)->tree = nullptr;
        auto view = GetTemplateChild(L"ListControl").try_as<Controls::TreeViewList>();
        if (!view) view = visual.get().try_as<Controls::TreeViewList>();
        list = view;
        if (view)
        {
            get_self<TreeViewList>(view)->tree = self().as<Controls::TreeView>();
            configure();
            refresh();
        }
    }

    void TreeView::configure()
    {
        if (auto view = list.get())
        {
            Flag guard(syncing);
            // Multiple selection belongs to the hierarchy, including collapsed
            // descendants. The flattened list only owns single selection.
            view.SelectionMode(SelectionMode() == Mode::Single ? ListViewSelectionMode::Single : ListViewSelectionMode::None);
            view.IsMultiSelectCheckBoxEnabled(false);
            view.IsItemClickEnabled(true);
            view.AllowDrop(AllowDrop());
            view.CanReorderItems(CanReorderItems());
            view.CanDragItems(CanDragItems() || CanReorderItems());
        }
    }

    void TreeView::replaced(Property const& key, Object const& old, Object const& value)
    {
        Control::replaced(key, old, value);
        if (&key == &ItemsSourceDescriptor)
        {
            get_self<TreeViewNode>(origin())->items_source(value);
            refresh();
        }
        else if (&key == &SelectedItemDescriptor)
        {
            if (value != item(SelectedNode())) SelectedNode(find(value));
        }
        else if (&key == &SelectionModeDescriptor)
        {
            configure();
            if (SelectionMode() == Mode::Single) SelectedNode(SelectedNode());
            else update_list_selection();
        }
        else if (&key == &CanDragItemsDescriptor || &key == &CanReorderItemsDescriptor || &key == &AllowDropDescriptor)
            configure();
    }

    void TreeView::node_changed(Node const& node, TreeViewNode::Update kind)
    {
        if (moving) return;
        if (kind == TreeViewNode::Update::Reset) resetting = true;
        if ((kind == TreeViewNode::Update::Structure || kind == TreeViewNode::Update::Reset) &&
            SelectionMode() == Mode::Multiple && node != origin())
        {
            if (get_self<TreeViewNode>(node)->selection == State::Full) set_branch(node, true);
            else derive_parent(node);
        }
        if (kind == TreeViewNode::Update::Glyph)
        {
            if (auto row = ContainerFromNode(node).try_as<Row>()) get_self<TreeViewItem>(row)->refresh();
            return;
        }
        if (kind == TreeViewNode::Update::Expansion && index(node) >= 0)
        {
            if (auto row = ContainerFromNode(node).try_as<Row>()) get_self<TreeViewItem>(row)->refresh();
            if (node.IsExpanded())
            {
                using Args = Controls::TreeViewExpandingEventArgs;
                raise<Handler<Args>>(L"Microsoft.UI.Xaml.Controls.TreeView.Expanding", self().as<Controls::TreeView>(),
                    make_self<TreeViewExpandingEventArgs>(node).as<Args>());
            }
            else
            {
                using Args = Controls::TreeViewCollapsedEventArgs;
                raise<Handler<Args>>(L"Microsoft.UI.Xaml.Controls.TreeView.Collapsed", self().as<Controls::TreeView>(),
                    make_self<TreeViewCollapsedEventArgs>(node).as<Args>());
            }
        }
        refresh();
    }

    void TreeView::refresh()
    {
        if (refreshing) { repeat = true; return; }
        Flag guard(refreshing);
        do
        {
            repeat = false;
            if (auto view = list.get()) refresh_rows(view, all_nodes(true));
            if (!repeat) publish();
        } while (repeat);
    }

    void TreeView::refresh_rows(Controls::TreeViewList const& view, List const& rows)
    {
        Flag guard(syncing);
        bool clear = std::exchange(resetting, false);
        auto data = view.ItemsSource().try_as<Controls::ItemCollection>();
        if (!data)
        {
            // Keep a stable observable view so consumers can retain it and
            // listen for row edits across expansion, collapse and source resets.
            auto collection = make_self<ItemCollection>();
            std::vector<Object> initial;
            visible.clear();
            levels.clear();
            for (auto const& node : rows)
            {
                visible.emplace_back(node);
                levels.push_back(node.Depth());
                initial.push_back(item(node));
            }
            collection->ReplaceAll(initial);
            view.ItemsSource(collection.as<Controls::ItemCollection>());
            return;
        }

        size_t first{}, last = visible.size(), end = rows.size();
        auto matches = [&](size_t old, size_t next)
        {
            return visible[old].get() == rows[next] && data.GetAt(uint32_t(old)) == item(rows[next]);
        };
        while (first < last && first < end && matches(first, first)) ++first;
        while (last > first && end > first && matches(last - 1, end - 1)) { --last; --end; }
        if (first == last && first == end) return;
        auto focused = XamlRoot() ? Input::FocusManager::GetFocusedElement(XamlRoot()).try_as<Visual>() : nullptr;
        bool restore{};
        for (auto current = focused; current; current = node(current).visual_parent())
        {
            auto i = view.IndexFromContainer(current);
            if (i >= 0) { restore = size_t(i) >= first && size_t(i) < last; break; }
        }
        auto remove = [&](size_t i)
        {
            // Update the node map before the vector notification. Preparing
            // a recycled row can synchronously query the new mapping.
            visible.erase(visible.begin() + i);
            levels.erase(levels.begin() + i);
            --last;
            data.RemoveAt(uint32_t(i));
        };
        if (clear)
        {
            while (last > first && !repeat) remove(last - 1);
        }
        else
        {
            // Remove descendants before their parent. Siblings slide into
            // the same slot, so a collapse can notify the same index twice.
            auto removeSubtree = [&](auto&& recurse, size_t pos) -> void
            {
                while (!repeat && pos + 1 < last && levels[pos + 1] > levels[pos]) recurse(recurse, pos + 1);
                if (!repeat) remove(pos);
            };
            while (last > first && !repeat) removeSubtree(removeSubtree, first);
        }
        for (size_t i = first; i < end && !repeat; ++i)
        {
            visible.insert(visible.begin() + i, make_weak(rows[i]));
            levels.insert(levels.begin() + i, rows[i].Depth());
            data.InsertAt(uint32_t(i), item(rows[i]));
        }
        if (restore && !repeat && !rows.empty()) focus(rows[std::min(first, rows.size() - 1)]);
    }

    void TreeView::redraw()
    {
        if (auto view = list.get())
            for (int32_t i = 0; i < int32_t(visible.size()); ++i)
                if (auto row = view.ContainerFromIndex(i).try_as<Row>()) get_self<TreeViewItem>(row)->refresh();
    }

    TreeView::Nodes TreeView::SelectedNodes()
    {
        if (!chosen.get())
        {
            auto nodes = make_self<TreeNodeVector>();
            nodes->edited = [weak = get_weak()](auto, uint32_t)
            {
                if (auto owner = weak.get())
                    owner->apply(get_self<TreeNodeVector>(owner->SelectedNodes())->snapshot(), true);
            };
            chosen.set(nodes.as<Nodes>());
        }
        return chosen.get();
    }

    TreeView::Items TreeView::SelectedItems()
    {
        if (!list.get()) return nullptr;
        if (!values.get())
        {
            auto items = make_self<ItemCollection>();
            items->VectorChanged([weak = get_weak()](auto const& sender, auto const&)
            {
                if (auto owner = weak.get(); owner && !owner->syncing)
                {
                    List next;
                    for (auto const& value : sender.template as<Items>())
                        if (auto node = owner->find(value)) next.push_back(node);
                    owner->apply(next, true);
                }
            });
            values.set(items.as<Items>());
        }
        return values.get();
    }

    TreeView::Node TreeView::SelectedNode()
    {
        return selected.empty() ? nullptr : selected.front().get();
    }

    void TreeView::SelectedNode(Node const& node)
    {
        apply(node ? List{ node } : List{});
    }

    void TreeView::set_branch(Node const& node, bool value)
    {
        get_self<TreeViewNode>(node)->selection = value ? State::Full : State::None;
        if (node.HasChildren())
            for (auto const& child : node.Children()) set_branch(child, value);
    }

    void TreeView::derive_parent(Node const& parent)
    {
        for (auto current = parent; current && current != origin(); current = current.Parent())
        {
            bool any{}, all{ true };
            for (auto const& child : current.Children())
            {
                auto state = get_self<TreeViewNode>(child)->selection;
                any |= state != State::None;
                all &= state == State::Full;
            }
            get_self<TreeViewNode>(current)->selection = !any ? State::None : all ? State::Full : State::Partial;
        }
    }

    void TreeView::apply(List const& next, bool fromEdit)
    {
        if (SelectionMode() == Mode::Multiple && fromEdit)
        {
            List before;
            for (auto const& entry : selected) if (auto node = entry.get()) before.push_back(node);
            auto change = [&](List const& source, List const& other, bool add)
            {
                for (auto const& node : source)
                    if (std::find(other.begin(), other.end(), node) == other.end())
                    {
                        set_branch(node, add);
                        derive_parent(node.Parent());
                    }
            };
            change(before, next, false);
            change(next, before, true);
        }
        else
        {
            for (auto const& node : all_nodes(false)) get_self<TreeViewNode>(node)->selection = State::None;
            if (!next.empty() && SelectionMode() != Mode::None)
            {
                if (SelectionMode() == Mode::Multiple)
                    for (auto const& node : next)
                    {
                        set_branch(node, true);
                        derive_parent(node.Parent());
                    }
                else get_self<TreeViewNode>(next.back())->selection = State::Full;
            }
        }
        publish();
    }

    void TreeView::select(Node const& node, bool value)
    {
        if (SelectionMode() == Mode::None || !node) return;
        if (SelectionMode() == Mode::Multiple)
        {
            set_branch(node, value);
            derive_parent(node.Parent());
            publish();
        }
        else if (value || SelectedNode() == node) SelectedNode(value ? node : nullptr);
    }

    void TreeView::SelectAll()
    {
        if (SelectionMode() == Mode::Multiple)
        {
            for (auto const& node : RootNodes()) set_branch(node, true);
            publish();
        }
    }

    void TreeView::from_list(std::vector<int32_t> const& indices)
    {
        if (syncing || SelectionMode() != Mode::Single) return;
        List next;
        for (auto pos : indices) if (auto node = at(pos)) next.push_back(node);
        apply(next, true);
    }

    void TreeView::update_list_selection()
    {
        if (auto view = list.get())
        {
            Flag lock(syncing);
            TreeViewList::Indices indices;
            if (SelectionMode() == Mode::Single)
                if (auto i = index(SelectedNode()); i >= 0 && uint32_t(i) < view.Items().Size()) indices.push_back(i);
            auto impl = get_self<TreeViewList>(view);
            if (impl->selected_indices() != indices) impl->sync(std::move(indices));
            redraw();
        }
    }

    void TreeView::publish()
    {
        if (publishing) { redirected = true; return; }
        Flag guard(publishing);
        List before;
        for (auto const& entry : selected) if (auto node = entry.get()) before.push_back(node);
        List next;
        // SelectedItem callbacks may redirect selection. Publish only the net
        // change after the node, both vectors and the list agree again.
        for (int pass = 0; pass < 8; ++pass)
        {
            redirected = false;
            next.clear();
            std::set<void*> full;
            auto nodes = all_nodes(false);
            for (auto const& node : nodes)
                if (get_self<TreeViewNode>(node)->selection == State::Full) full.insert(winrt::get_abi(node));
            for (auto const& entry : selected)
                if (auto node = entry.get(); node && full.erase(winrt::get_abi(node))) next.push_back(node);
            for (auto const& node : nodes) if (full.erase(winrt::get_abi(node))) next.push_back(node);
            selected.clear();
            std::vector<Object> data;
            for (auto const& node : next)
            {
                selected.emplace_back(node);
                data.push_back(item(node));
            }
            {
                Flag lock(syncing);
                get_self<TreeNodeVector>(SelectedNodes())->synchronize(next);
                auto items = SelectedItems();
                if (items && mux::runtime::item_snapshot(items) != data) items.ReplaceAll(data);
            }
            if (auto first = item(SelectedNode()); SelectedItem() != first) SelectedItem(first);
            if (!redirected) update_list_selection();
            if (!redirected) break;
        }
        if (before == next) return;
        auto difference = [&](List const& first, List const& second)
        {
            auto vector = make<mux::runtime::ObjectVector<Object>>();
            for (auto const& node : first)
                if (std::find(second.begin(), second.end(), node) == second.end()) vector.Append(item(node));
            return vector;
        };
        auto args = make_self<TreeViewSelectionChangedEventArgs>(difference(next, before), difference(before, next));
        publishing = false;
        using Args = Controls::TreeViewSelectionChangedEventArgs;
        raise<Handler<Args>>(L"Microsoft.UI.Xaml.Controls.TreeView.SelectionChanged", self().as<Controls::TreeView>(), args.as<Args>());
    }

    void TreeView::invoke(Object const& value)
    {
        using Args = Controls::TreeViewItemInvokedEventArgs;
        raise<Handler<Args>>(L"Microsoft.UI.Xaml.Controls.TreeView.ItemInvoked", self().as<Controls::TreeView>(),
            make_self<TreeViewItemInvokedEventArgs>(value).as<Args>());
    }

    void TreeView::start_drag(Controls::DragItemsStartingEventArgs const& args)
    {
        if (!CanDragItems()) return;
        using Args = Controls::TreeViewDragItemsStartingEventArgs;
        raise<Handler<Args>>(L"Microsoft.UI.Xaml.Controls.TreeView.DragItemsStarting", self().as<Controls::TreeView>(),
            make_self<TreeViewDragItemsStartingEventArgs>(args).as<Args>());
    }

    void TreeView::end_drag(Controls::DragItemsCompletedEventArgs const& args)
    {
        if (!CanDragItems()) return;
        auto node = args.Items().Size() ? find(args.Items().GetAt(0), false) : nullptr;
        auto parent = node ? node.Parent() : nullptr;
        using Args = Controls::TreeViewDragItemsCompletedEventArgs;
        raise<Handler<Args>>(L"Microsoft.UI.Xaml.Controls.TreeView.DragItemsCompleted", self().as<Controls::TreeView>(),
            make_self<TreeViewDragItemsCompletedEventArgs>(args, parent == origin() ? nullptr : item(parent)).as<Args>());
    }

    void TreeView::focus(Node const& node)
    {
        if (auto view = list.get(); view && index(node) >= 0)
        {
            view.ScrollIntoView(item(node));
            view.UpdateLayout();
            if (auto row = ContainerFromNode(node).try_as<Row>()) row.Focus(Xaml::FocusState::Keyboard);
        }
    }

    bool TreeView::move(List const& nodes, Node const& parent, uint32_t position)
    {
        if (!parent || nodes.empty() || !CanReorderItems()) return false;
        for (auto p = parent; p; p = p.Parent())
            if (std::find(nodes.begin(), nodes.end(), p) != nodes.end()) return false;
        {
            Flag guard(moving);
            for (auto const& node : nodes)
            {
                auto old = node.Parent();
                uint32_t i{};
                if (!old || !old.Children().IndexOf(node, i)) continue;
                if (old == parent && i < position) --position;
                old.Children().RemoveAt(i);
                if (SelectionMode() == Mode::Multiple) derive_parent(old);
            }
            for (auto const& node : nodes)
                parent.Children().InsertAt(std::min(position++, parent.Children().Size()), node);
            if (SelectionMode() == Mode::Multiple) derive_parent(parent);
        }
        refresh();
        return true;
    }

    void TreeView::reorder(Node const& node, bool forward)
    {
        auto parent = node.Parent();
        uint32_t pos{};
        if (!parent || !parent.Children().IndexOf(node, pos)) return;
        if (forward ? pos + 1 >= parent.Children().Size() : !pos) return;
        if (node.IsExpanded()) node.IsExpanded(false);
        if (move({ node }, parent, forward ? pos + 2 : pos - 1)) focus(node);
    }

    TreeView::Mode TreeView::DefaultSelectionMode() { return Mode::Single; }

    bool TreeView::DefaultCanDragItems() { return true; }

    bool TreeView::DefaultCanReorderItems() { return true; }

    TreeView::Nodes TreeView::RootNodes() { return origin().Children(); }

    void TreeView::Expand(Node const& node) { if (node) node.IsExpanded(true); }

    void TreeView::Collapse(Node const& node) { if (node) node.IsExpanded(false); }
}
