// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.Primitives.TabViewListView.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    struct TabViewListView : generated::TabViewListViewT<TabViewListView>
    {
        using Tab = Controls::TabViewItem;
        TabViewListView();
        bool IsItemItsOwnContainerOverride(Object const& value) override { return !!value.try_as<Tab>(); }
        Container GetContainerForItemOverride() override { return Tab{}; }
        void PrepareContainerForItemOverride(Container const&, Object const&) override;
        void ClearContainerForItemOverride(Container const&, Object const&) override;
        Controls::Panel new_panel() override;
        void OnKeyDown(Input::KeyRoutedEventArgs const&) override;
        void OnDragOver(Xaml::DragEventArgs const&) override;
        void OnDragEnter(Xaml::DragEventArgs const&) override;
        void OnDragLeave(Xaml::DragEventArgs const&) override;
        void OnDrop(Xaml::DragEventArgs const&) override;
        weak_ref<Controls::TabView> view;
    };
}
