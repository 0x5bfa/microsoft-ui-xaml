// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/ListViewBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsPresenter/ItemsPresenter.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsPanelTemplate/ItemsPanelTemplate.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/ChoosingItemContainerEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/ChoosingGroupHeaderContainerEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBase/ContainerContentChangingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ListViewBaseHeaderItem/ListViewBaseHeaderItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/SelectorItem/SelectorItem.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using ContentArgs = Controls::ContainerContentChangingEventArgs;
    using ContentImpl = implementation::ContainerContentChangingEventArgs;
    using List = Controls::ListViewBase;
    template<class Args> using ListHandler = winrt::Windows::Foundation::TypedEventHandler<List, Args>;

    ListViewBase::Peer ListViewBase::OnCreateAutomationPeer()
    {
        return Automation::Peers::ListViewBaseAutomationPeer(self().as<List>());
    }

    ListViewBase::Visual ListViewBase::default_content()
    {
        Controls::ScrollViewer scroll;
        scroll.Name(L"ScrollViewer");
        scroll.IsTabStop(false);
        Controls::ItemsPresenter host;
        host.Name(L"ItemsPresenter");
        viewer = scroll;
        template_binding(host, Controls::ItemsPresenter::HeaderProperty(), HeaderProperty());
        template_binding(host, Controls::ItemsPresenter::HeaderTemplateProperty(), HeaderTemplateProperty());
        template_binding(host, Controls::ItemsPresenter::HeaderTransitionsProperty(), HeaderTransitionsProperty());
        template_binding(host, Controls::ItemsPresenter::FooterProperty(), FooterProperty());
        template_binding(host, Controls::ItemsPresenter::FooterTemplateProperty(), FooterTemplateProperty());
        template_binding(host, Controls::ItemsPresenter::FooterTransitionsProperty(), FooterTransitionsProperty());
        bind_presenter(host);
        bool across = horizontal();
        scroll.HorizontalScrollMode(across ? ScrollMode::Enabled : ScrollMode::Disabled);
        scroll.VerticalScrollMode(across ? ScrollMode::Disabled : ScrollMode::Enabled);
        scroll.HorizontalScrollBarVisibility(across ? ScrollBarVisibility::Auto : ScrollBarVisibility::Disabled);
        scroll.VerticalScrollBarVisibility(across ? ScrollBarVisibility::Disabled : ScrollBarVisibility::Auto);
        scroll.Content(host);
        return scroll;
    }

    void ListViewBase::OnApplyTemplate()
    {
        Selector::OnApplyTemplate();
        if (!watchingDrag)
        {
            watchingDrag = true;
            DragStarting([weak = get_weak()](auto const&, Xaml::DragStartingEventArgs const& e)
            {
                if (auto view = weak.get(); view && !view->IsDragSource() && !e.Cancel())
                {
                    auto index = view->IndexFromContainer(e.OriginalSource().try_as<Container>());
                    if (index < 0) index = view->pressIndex;
                    if (index < 0) return;
                    view->begin_drag(index, e.Data());
                    if (!view->IsDragSource()) e.Cancel(true);
                }
            });
            DropCompleted([weak = get_weak()](auto const&, Xaml::DropCompletedEventArgs const& e)
            {
                if (auto view = weak.get()) view->finish_drag(e.DropResult());
            });
        }
        if (!Template()) return;
        auto scroll = GetTemplateChild(L"ScrollViewer").try_as<Controls::ScrollViewer>();
        auto host = GetTemplateChild(L"ItemsPresenter").try_as<Controls::ItemsPresenter>();
        if (!scroll) scroll = visual.get().try_as<Controls::ScrollViewer>();
        if (!host && scroll) host = scroll.Content().try_as<Controls::ItemsPresenter>();
        if (!host) host = visual.get().try_as<Controls::ItemsPresenter>();
        viewer = scroll;
        if (host) bind_presenter(host);
    }

    void ListViewBase::bind_presenter(Controls::ItemsPresenter const& host)
    {
        if (presenter.get() == host && panel.get()) return;
        clear_slots();
        Controls::Panel target{ nullptr };
        if (auto blueprint = ItemsPanel())
            if (auto& build = get_self<ItemsPanelTemplate>(blueprint)->build) target = build();
        if (!target) target = new_panel();
        presenter = host;
        panel.set(target);
        get_self<ItemsPresenter>(host)->attach(target);
        refresh_items();
    }

    bool ListViewBase::horizontal()
    {
        if (auto host = presenter.get()) return get_self<ItemsPresenter>(host)->orientation() == Controls::Orientation::Horizontal;
        return false;
    }

    void ListViewBase::replaced(Property const& key, Object const& old, Object const& value)
    {
        if (&key == &ItemsPanelDescriptor && applied)
        {
            if (auto host = presenter.get())
            {
                clear_slots();
                panel.set(nullptr);
                bind_presenter(host);
                if (auto scroll = viewer.get(); scroll && !Template())
                {
                    bool across = horizontal();
                    scroll.HorizontalScrollMode(across ? ScrollMode::Enabled : ScrollMode::Disabled);
                    scroll.VerticalScrollMode(across ? ScrollMode::Disabled : ScrollMode::Enabled);
                    scroll.HorizontalScrollBarVisibility(across ? ScrollBarVisibility::Auto : ScrollBarVisibility::Disabled);
                    scroll.VerticalScrollBarVisibility(across ? ScrollBarVisibility::Disabled : ScrollBarVisibility::Auto);
                }
                return;
            }
        }
        if (&key == &TemplateDescriptor)
        {
            clear_slots();
            panel.set(nullptr);
            presenter = {};
            viewer = {};
        }
        if (&key == &ItemsSourceDescriptor)
        {
            pendingLoadMore.set(nullptr);
            loading = false;
            visibleStart = visibleEnd = cacheStart = cacheEnd = -1;
        }
        Selector::replaced(key, old, value);
        if (&key == &SelectionModeDescriptor)
        {
            anchor = -1;
            if (SelectionMode() == Mode::None) select_only(-1);
            else if (!multiple() && SelectedIndex() >= 0) select_only(SelectedIndex());
        }
        if (&key == &SelectionModeDescriptor || &key == &IsMultiSelectCheckBoxEnabledDescriptor ||
            &key == &CanReorderItemsDescriptor || &key == &ReorderModeDescriptor || &key == &IsEnabledDescriptor)
        {
            update_state(true);
            refresh_containers();
        }
    }

    void ListViewBase::items_changed(Change const& change)
    {
        ++revision;
        auto action = change.CollectionChange();
        auto at = action == Action::Reset ? -1 : int32_t(change.Index());
        auto rebase = [&](int32_t& index)
        {
            if (index < 0) return;
            if (action == Action::Reset || ((action == Action::ItemChanged || action == Action::ItemRemoved) && index == at))
                index = -1;
            else if (action == Action::ItemInserted && at <= index) ++index;
            else if (action == Action::ItemRemoved && at < index) --index;
        };
        rebase(anchor);
        rebase(pendingIndexScroll);
        rebase(pressIndex);
        if (!reordering)
        {
            rebase(dragIndex);
            for (auto& index : dragIndices) rebase(index);
            if (IsDragSource() && (dragIndex < 0 || std::find(dragIndices.begin(), dragIndices.end(), -1) != dragIndices.end()))
                finish_drag(Operation::None);
        }
        Selector::items_changed(change);
        if (auto info = ItemsSource().try_as<Data::ISelectionInfo>()) read_selection(info);
    }

    void ListViewBase::refresh_items()
    {
        if (populating) { repeat = true; return; }
        if (panel.get())
        {
            populating = true;
            struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ populating };
            do
            {
                repeat = false;
                populate();
            } while (repeat && panel.get());
        }
        InvalidateMeasure();
    }

    void ListViewBase::populate()
    {
        clear_slots();
        groupRows.clear();
        if (repeat || !panel.get()) return;
        auto target = panel.get();
        auto children = target.Children();
        auto view = ItemsSource().try_as<Data::ICollectionView>();
        auto groups = view ? view.CollectionGroups() : nullptr;
        if (groups)
        {
            int32_t groupIndex{}, first{};
            for (auto const& entry : groups)
            {
                auto group = entry.as<Data::ICollectionViewGroup>();
                choose_header(group, groupIndex++, first);
                if (repeat) return;
                first += int32_t(group.GroupItems().Size());
            }
        }
        // ItemLayout requests containers for its visible and cache ranges through
        // ItemContainerGenerator. Plain panels need all of their children now.
        bool virtualized = target.try_as<Controls::ItemsStackPanel>() || target.try_as<Controls::ItemsWrapGrid>() ||
            target.try_as<Controls::VirtualizingPanel>();
        if (virtualized) return;
        size_t group{};
        Visuals ordered;
        for (uint32_t i = 0; i <= Items().Size(); ++i)
        {
            while (group < groupRows.size() && groupRows[group].first == int32_t(i))
                ordered.push_back(groupRows[group++].header.get());
            if (i == Items().Size()) break;
            auto container = realize(i);
            if (repeat) return;
            ordered.push_back(container.as<Visual>());
        }
        children.ReplaceAll(ordered);
    }

    void ListViewBase::choose_header(Data::ICollectionViewGroup const& group, int32_t index, int32_t first)
    {
        auto value = group.Group();
        auto count = int32_t(group.GroupItems().Size());
        Controls::GroupStyle style{ nullptr };
        if (auto selector = GroupStyleSelector()) style = selector.SelectGroupStyle(value, 0);
        if (!style && GroupStyle().Size()) style = GroupStyle().GetAt(0);
        if (!count && style && style.HidesIfEmpty()) return;
        HeaderRow header{ nullptr };
        constexpr auto event = L"Microsoft.UI.Xaml.Controls.ListViewBase.ChoosingGroupHeaderContainer";
        if (has_handler(event))
        {
            auto args = make_self<ChoosingGroupHeaderContainerEventArgs>();
            args->index = index;
            args->group.set(value);
            using Args = Controls::ChoosingGroupHeaderContainerEventArgs;
            raise<ListHandler<Args>>(event, self().as<List>(), args.as<Args>());
            header = args->GroupHeaderContainer();
        }
        if (!header) header = new_header();
        get_self<ListViewBaseHeaderItem>(header)->groupIndex = index;
        if (style)
        {
            if (auto theme = style.HeaderContainerStyle()) header.Style(theme);
            header.ContentTemplate(style.HeaderTemplate());
            header.ContentTemplateSelector(style.HeaderTemplateSelector());
        }
        header.DataContext(value);
        header.Content(value);
        groupRows.push_back({ first, count, make_weak(header) });
        // The panel owns the header until the ordered children are published.
        panel.get().Children().Append(header);
    }

    ListViewBase::Container ListViewBase::realize(uint32_t index, bool prepare)
    {
        if (auto existing = ContainerFromIndex(int32_t(index))) return existing;
        constexpr auto event = L"Microsoft.UI.Xaml.Controls.ListViewBase.ChoosingItemContainer";
        auto item = Items().GetAt(index);
        if (!has_handler(event) || overridable().IsItemItsOwnContainerOverride(item))
            return ItemsControl::realize(index, prepare);
        auto before = revision;
        auto args = make_self<ChoosingItemContainerEventArgs>();
        args->index = int32_t(index);
        args->item.set(item);
        using Args = Controls::ChoosingItemContainerEventArgs;
        raise<ListHandler<Args>>(event, self().as<List>(), args.as<Args>());
        if (repeat || before != revision || index >= Items().Size() || !mux::runtime::same_item(item, Items().GetAt(index))) return nullptr;
        auto row = args->ItemContainer();
        if (!row) return ItemsControl::realize(index, prepare);
        if (IndexFromContainer(row) >= 0 || node(row).visual_parent()) throw hresult_invalid_argument();
        std::erase_if(recycled, [&](auto const& slot) { return slot->container.get() == row; });
        if (slots.size() <= index) slots.resize(index + 1);
        auto slot = std::make_unique<Slot>(tracking);
        slot->item.set(item);
        slot->container.set(row);
        slots[index] = std::move(slot);
        rowState.insert_or_assign(get_abi(row), RowState{ int32_t(index), args->IsContainerPrepared() });
        if (prepare) overridable().PrepareContainerForItemOverride(row, item);
        return row;
    }

    void ListViewBase::bind_row(Row const& row, int32_t index)
    {
        auto impl = get_self<Primitives::implementation::SelectorItem>(row);
        impl->attach(nullptr);
        row.IsSelected(selected(index));
        impl->attach(self().as<Primitives::Selector>());
        impl->update_state(false);
    }

    void ListViewBase::PrepareContainerForItemOverride(Container const& container, Object const& item)
    {
        auto row = container.try_as<Row>();
        auto index = IndexFromContainer(container);
        if (!row || index < 0) { Selector::PrepareContainerForItemOverride(container, item); return; }
        for (auto const& group : groupRows)
            if (index >= group.first && index - group.first < group.count)
            {
                slots[index]->header = group.header.get();
                break;
            }
        auto& state = rowState.try_emplace(get_abi(row), RowState{ index }).first->second;
        bool alreadyPrepared = std::exchange(state.prepared, false);
        bool defer = !alreadyPrepared && container != item && defer_content();
        if (!alreadyPrepared && !defer && !has_handler(L"Microsoft.UI.Xaml.Controls.ListViewBase.ContainerContentChanging"))
            Selector::PrepareContainerForItemOverride(container, item);
        else
        {
            if (!alreadyPrepared && container != item)
            {
                auto style = ItemContainerStyle();
                if (!style) if (auto selector = ItemContainerStyleSelector()) style = selector.SelectStyle(item, row);
                if (style) row.Style(style);
                row.ContentTemplate(ItemTemplate());
                row.ContentTemplateSelector(ItemTemplateSelector());
            }
            bind_row(row, index);
            if (!alreadyPrepared && container != item && (row.ContentTemplate() || row.Template()))
                row.ApplyTemplate();
            if (IndexFromContainer(row) != index) return;
            auto handled = content_changing(row, item, index, false, defer);
            if (!handled && !alreadyPrepared && container != item && IndexFromContainer(row) == index)
            {
                row.DataContext(item);
                row.Content(mux::runtime::item_value(item, DisplayMemberPath()));
            }
        }
    }

    void ListViewBase::ClearContainerForItemOverride(Container const& container, Object const& item)
    {
        if (auto row = container.try_as<Row>())
        {
            std::erase_if(phases, [&](auto const& phase) { return phase->args.get().ItemContainer() == row; });
            auto old = rowState.extract(get_abi(row));
            if (!old.empty() && old.mapped().placeholder) placeholder(row, false);
            content_changing(row, item, old.empty() ? -1 : old.mapped().index, true);
        }
        Selector::ClearContainerForItemOverride(container, item);
    }

    ListViewBase::Size ListViewBase::MeasureOverride(Size const& size)
    {
        measureStart = std::chrono::steady_clock::now();
        return Selector::MeasureOverride(size);
    }

    bool ListViewBase::defer_content()
    {
        if (!measuring || !ShowsScrollingPlaceholders() || viewChanging || !DispatcherQueue() ||
            std::chrono::steady_clock::now() - measureStart < budget) return false;
        auto scroll = viewer.get();
        if (!scroll) return false;
        // A fresh layout has no sample for estimating the placeholder size.
        if (auto stack = ItemsPanelRoot().try_as<Controls::ItemsStackPanel>())
            return stack.ScrollingDirection() != PanelScrollingDirection::None;
        if (auto wrap = ItemsPanelRoot().try_as<Controls::ItemsWrapGrid>())
            return wrap.ScrollingDirection() != PanelScrollingDirection::None;
        return false;
    }

    void ListViewBase::placeholder(Row const& row, bool visible)
    {
        auto impl = get_self<Primitives::implementation::SelectorItem>(row);
        if (!visible)
        {
            impl->update(MinWidthDescriptor, Source::Inherited, std::nullopt);
            impl->update(MinHeightDescriptor, Source::Inherited, std::nullopt);
            impl->update(BackgroundDescriptor, Source::Inherited, std::nullopt);
            return;
        }
        auto old = row.RenderSize();
        if (old.Width <= 0 || old.Height <= 0)
            if (auto sample = ContainerFromIndex(visibleStart).try_as<Visual>()) old = sample.RenderSize();
        if (old.Width > 0) impl->update(MinWidthDescriptor, Source::Inherited, box_value(double(old.Width)));
        if (old.Height > 0) impl->update(MinHeightDescriptor, Source::Inherited, box_value(double(old.Height)));
        auto color = resource(L"ListViewItemPlaceholderBackground");
        Media::Brush brush = color ? color->try_as<Media::Brush>() : nullptr;
        if (!brush) brush = Media::SolidColorBrush({ 32, 128, 128, 128 });
        impl->update(BackgroundDescriptor, Source::Inherited, brush);
    }

    bool ListViewBase::content_changing(Row const& row, Object const& item, int32_t index, bool recycling, bool defer)
    {
        constexpr auto event = L"Microsoft.UI.Xaml.Controls.ListViewBase.ContainerContentChanging";
        if (!defer && !has_handler(event)) return false;
        auto args = make_self<ContentImpl>();
        args->item.set(item);
        args->index = index;
        args->recycling = recycling;
        args->container = row;
        auto value = args.as<ContentArgs>();
        if (has_handler(event)) raise<ListHandler<ContentArgs>>(event, self().as<List>(), value);
        if (!recycling && IndexFromContainer(row) != index) return true;
        if (defer && !args->Handled())
        {
            rowState.at(get_abi(row)).placeholder = true;
            placeholder(row, true);
            args->setContent = true;
        }
        if (args->callback.get() || args->setContent) enqueue_phase(value);
        return defer || args->Handled();
    }

    void ListViewBase::enqueue_phase(ContentArgs const& args)
    {
        auto next = std::make_unique<Phase>(tracking);
        next->args.set(args);
        phases.push_back(std::move(next));
        if (phaseScheduled) return;
        phaseScheduled = true;
        auto queue = DispatcherQueue();
        if (queue && queue.TryEnqueue([weak = get_weak()] { if (auto owner = weak.get()) owner->run_phases(); })) return;
        run_phases();
    }

    void ListViewBase::run_phases()
    {
        auto start = std::chrono::steady_clock::now();
        while (!phases.empty())
        {
            auto next = std::min_element(phases.begin(), phases.end(), [](auto const& a, auto const& b)
            {
                return a->args.get().Phase() < b->args.get().Phase();
            });
            auto args = (*next)->args.get();
            phases.erase(next);
            auto impl = get_self<ContentImpl>(args);
            auto row = args.ItemContainer();
            if (!row || IndexFromContainer(row) != (args.InRecycleQueue() ? -1 : args.ItemIndex())) continue;
            if (std::exchange(impl->setContent, false))
            {
                auto state = rowState.find(get_abi(row));
                if (state == rowState.end() || !std::exchange(state->second.placeholder, false)) continue;
                placeholder(row, false);
                row.DataContext(args.Item());
                row.Content(mux::runtime::item_value(args.Item(), DisplayMemberPath()));
                if (IndexFromContainer(row) != args.ItemIndex()) continue;
            }
            auto callback = impl->callback.get();
            impl->callback.set(nullptr);
            args.Handled(false);
            if (callback) callback(self().as<List>(), args);
            if (impl->callback.get()) enqueue_phase(args);
            if (!phases.empty() && std::chrono::steady_clock::now() - start >= budget)
            {
                auto queue = DispatcherQueue();
                if (queue && queue.TryEnqueue([weak = get_weak()] { if (auto owner = weak.get()) owner->run_phases(); })) return;
            }
        }
        phaseScheduled = false;
    }
}
