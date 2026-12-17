// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls.Primitives/TabViewListView/TabViewListView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TabView/TabViewItem.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using ViewImpl = Controls::implementation::TabView;
    using TabImpl = Controls::implementation::TabViewItem;

    TabViewListView::TabViewListView()
    {
        ChoosingItemContainer([weak = get_weak()](auto const&, Controls::ChoosingItemContainerEventArgs const& args)
        {
            auto list = weak.get();
            if (!list) return;
            auto blueprint = list->ItemTemplate();
            if (!blueprint)
                if (auto selector = list->ItemTemplateSelector()) blueprint = selector.SelectTemplate(args.Item(), list->self());
            if (!blueprint) return;
            Xaml::ElementFactoryGetArgs request;
            request.Data(args.Item());
            request.Parent(list->self());
            auto content = blueprint.as<Xaml::IElementFactory>().GetElement(request);
            auto row = content.try_as<Tab>();
            if (!row)
            {
                row = Tab{};
                row.DataContext(args.Item());
                row.Header(content);
                row.ContentTemplate(blueprint);
                row.Content(args.Item());
            }
            args.ItemContainer(row);
            args.IsContainerPrepared(true);
        });
    }

    Controls::Panel TabViewListView::new_panel()
    {
        Controls::ItemsStackPanel stack;
        stack.Orientation(Controls::Orientation::Horizontal);
        return stack;
    }

    void TabViewListView::PrepareContainerForItemOverride(Container const& element, Object const& item)
    {
        ListView::PrepareContainerForItemOverride(element, item);
        if (auto tab = element.try_as<Tab>())
        {
            auto owner = view.get();
            get_self<TabImpl>(tab)->view = owner;
            if (element != item && !ItemTemplate() && !ItemTemplateSelector()) tab.Header(item);
            if (owner) get_self<ViewImpl>(owner)->tab_prepared(tab);
        }
    }

    void TabViewListView::ClearContainerForItemOverride(Container const& element, Object const& item)
    {
        if (auto tab = element.try_as<Tab>()) get_self<TabImpl>(tab)->view = nullptr;
        ListView::ClearContainerForItemOverride(element, item);
    }

    void TabViewListView::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        // The strip is horizontal. Let directional focus navigation handle vertical moves.
        using mux::runtime::Key;
        if (args.Key() != Key::Up && args.Key() != Key::Down) ListView::OnKeyDown(args);
    }

    void TabViewListView::OnDragOver(Xaml::DragEventArgs const& args)
    {
        if (auto owner = view.get()) get_self<ViewImpl>(owner)->drag_over(args);
        if (!args.Handled()) ListView::OnDragOver(args);
    }

    void TabViewListView::OnDragEnter(Xaml::DragEventArgs const& args)
    {
        ListView::OnDragEnter(args);
        if (auto owner = view.get(); owner && !IsDragSource()) get_self<ViewImpl>(owner)->external_drag(true);
    }

    void TabViewListView::OnDragLeave(Xaml::DragEventArgs const& args)
    {
        ListView::OnDragLeave(args);
        if (auto owner = view.get()) get_self<ViewImpl>(owner)->external_drag(false);
    }

    void TabViewListView::OnDrop(Xaml::DragEventArgs const& args)
    {
        ListView::OnDrop(args);
        if (auto owner = view.get()) get_self<ViewImpl>(owner)->drop(args);
    }

    bool TabViewListView::IsItemItsOwnContainerOverride(Object const& value) { return !!value.try_as<Tab>(); }

    TabViewListView::Container TabViewListView::GetContainerForItemOverride() { return Tab{}; }
}
