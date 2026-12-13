// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TreeViewList.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TreeViewList : generated::TreeViewListT<TreeViewList>
    {
        using Node = Controls::TreeViewNode;
        using RowItem = Controls::TreeViewItem;
        using Tree = Controls::TreeView;
        TreeViewList();
        weak_ref<Tree> tree;
        bool IsItemItsOwnContainerOverride(Object const& value) override { return !!value.try_as<RowItem>(); }
        Container GetContainerForItemOverride() override;
        void PrepareContainerForItemOverride(Container const&, Object const&) override;
        void ClearContainerForItemOverride(Container const&, Object const&) override;
        Peer OnCreateAutomationPeer() override;
        void sync(Indices indices) { apply_selection(std::move(indices)); }
        void OnPointerMoved(Input::PointerRoutedEventArgs const&) override;
        void OnPointerReleased(Input::PointerRoutedEventArgs const&) override;
        void OnDragOver(Xaml::DragEventArgs const&) override;
        void OnDrop(Xaml::DragEventArgs const&) override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
    private:
        bool target(Point const&, bool drop);
        void completed(Controls::DragItemsCompletedEventArgs const&);
        weak_ref<Node> hovered, destination;
        std::vector<weak_ref<Node>> dragged;
        UI::Dispatching::DispatcherQueueTimer timer{ nullptr };
        uint32_t destinationIndex{};
    };
}
