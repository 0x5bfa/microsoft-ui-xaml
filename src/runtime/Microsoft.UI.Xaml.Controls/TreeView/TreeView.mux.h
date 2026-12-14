// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TreeView.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TreeViewNode/TreeViewNode.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TreeView : generated::TreeViewT<TreeView>
    {
        using Node = Controls::TreeViewNode;
        using Row = Controls::TreeViewItem;
        using List = TreeNodeVector::List;
        using Nodes = TreeViewNode::Vector;
        using Items = tree_collections::IVector<Object>;
        using Mode = Controls::TreeViewSelectionMode;
        using State = TreeViewNode::Selection;
        using Container = Xaml::DependencyObject;
        static Mode DefaultSelectionMode() { return Mode::Single; }
        static bool DefaultCanDragItems() { return true; }
        static bool DefaultCanReorderItems() { return true; }

        TreeView();
        Nodes RootNodes() { return origin().Children(); }
        Nodes SelectedNodes();
        Items SelectedItems();
        Node SelectedNode();
        void SelectedNode(Node const&);
        void Expand(Node const& node) { if (node) node.IsExpanded(true); }
        void Collapse(Node const& node) { if (node) node.IsExpanded(false); }
        void SelectAll();
        Node NodeFromContainer(Container const&);
        Container ContainerFromNode(Node const&);
        Object ItemFromContainer(Container const&);
        Container ContainerFromItem(Object const&);
        Visual default_content() override;
        void OnApplyTemplate() override;
        void replaced(Property const&, Object const&, Object const&) override;

        Node at(int32_t);
        Object item(Node const&);
        Node find(Object const&, bool visibleFirst = true);
        void select(Node const&, bool);
        void from_list(std::vector<int32_t> const&);
        void reorder(Node const&, bool);
        bool move(List const&, Node const&, uint32_t);
        void start_drag(Controls::DragItemsStartingEventArgs const&);
        void end_drag(Controls::DragItemsCompletedEventArgs const&);
        void invoke(Object const&);
        void focus(Node const&);
        bool syncing{};
    private:
        Node origin();
        List all_nodes(bool visible);
        void node_changed(Node const&, TreeViewNode::Update);
        void refresh();
        void refresh_rows(Controls::TreeViewList const&, List const&);
        void configure();
        void redraw();
        void set_branch(Node const&, bool);
        void derive_parent(Node const&);
        void apply(List const&, bool fromEdit = false);
        void publish();
        void update_list_selection();
        int32_t index(Node const&);
        mux::runtime::tracker_ref<Node> root{ tracking };
        mux::runtime::tracker_ref<Nodes> chosen{ tracking };
        mux::runtime::tracker_ref<Items> values{ tracking };
        weak_ref<Controls::TreeViewList> list;
        std::vector<weak_ref<Node>> visible, selected;
        std::vector<int32_t> levels;
        bool resetting{};
        bool refreshing{}, repeat{}, moving{}, publishing{}, redirected{};
    };
}
