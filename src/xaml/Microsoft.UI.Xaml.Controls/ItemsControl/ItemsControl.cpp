// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_ITEMPEERS)
    ItemsControl::Peer ItemsControl::OnCreateAutomationPeer()
    {
        return Automation::Peers::ItemsControlAutomationPeer(self().as<Controls::ItemsControl>());
    }
#elif defined(WINUI_XAML_FROM_ITEMCONTAINERGENERATOR)
    Controls::ItemContainerGenerator ItemsControl::ItemContainerGenerator()
    {
        if (!generator.get())
            generator.set(make<implementation::ItemContainerGenerator>(self().as<Controls::ItemsControl>()));
        return generator.get();
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsPanelTemplate/ItemsPanelTemplate.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemsControl.h"
#include "xaml/hosting/Host.h"
#include "xaml/Microsoft.UI.Xaml.Media.Animation/Transition/Transition.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using namespace mux::runtime;

    ItemsControl::~ItemsControl()
    {
        try { if (vectorToken || collectionToken) disconnect(ItemsSource()); }
        catch (...) { /* The source may already have disconnected during shutdown. */ }
    }

    Controls::ItemCollection ItemsControl::Items()
    {
        if (!items.get())
        {
            auto value = make_self<implementation::ItemCollection>().as<Controls::ItemCollection>();
            value.VectorChanged([weak = get_weak()](auto const&, auto const& change)
            {
                if (auto owner = weak.get()) owner->items_changed(change);
            });
            items.set(value);
        }
        return items.get();
    }

    ItemsControl::Groups ItemsControl::GroupStyle()
    {
        if (!groups.get())
        {
            auto value = single_threaded_observable_vector<Controls::GroupStyle>();
            value.VectorChanged([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->refresh_items();
            });
            groups.set(value);
        }
        return groups.get();
    }

    void ItemsControl::disconnect(Object const& old)
    {
        if (vectorToken) old.as<Observable>().VectorChanged(std::exchange(vectorToken, event_token{}));
        if (collectionToken)
            old.as<Interop::INotifyCollectionChanged>().CollectionChanged(std::exchange(collectionToken, event_token{}));
    }

    void ItemsControl::source_changed(Object const& old, Object const& value)
    {
        disconnect(old);
        if (auto source = value.try_as<Observable>())
            vectorToken = source.VectorChanged([weak = get_weak()](auto const& sender, auto const& args)
            {
                if (auto owner = weak.get(); owner && owner->ItemsSource() == sender) owner->synchronize(args);
            });
        else if (auto observable = value.try_as<Interop::INotifyCollectionChanged>())
            collectionToken = observable.CollectionChanged([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->synchronize();
            });
        synchronize();
    }

    void ItemsControl::synchronize(Change const& change)
    {
        auto source = ItemsSource();
        auto values = item_snapshot(source);
        auto view = source.try_as<Data::ICollectionView>();
        update(IsGroupingDescriptor, Source::Inherited, box_value(view && !!view.CollectionGroups()));
        get_self<implementation::ItemCollection>(Items())->synchronize(values, !!source, change);
    }

    void ItemsControl::items_changed(Change const& change)
    {
        Media::Animation::implementation::Transition::items_changed(self().as<Controls::ItemsControl>(),
            change ? change.CollectionChange() : winrt::Windows::Foundation::Collections::CollectionChange::Reset);
        if (auto current = generator.get()) get_self<implementation::ItemContainerGenerator>(current)->notify(change);
        overridable().OnItemsChanged(change);
        refresh_items();
    }

    void ItemsControl::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ItemsSourceDescriptor) { source_changed(old, next); return; }
        if (&key == &ItemContainerStyleDescriptor)
            overridable().OnItemContainerStyleChanged(old.try_as<Xaml::Style>(), next.try_as<Xaml::Style>());
        if (&key == &ItemContainerStyleSelectorDescriptor)
            overridable().OnItemContainerStyleSelectorChanged(old.try_as<Controls::StyleSelector>(), next.try_as<Controls::StyleSelector>());
        if (&key == &ItemTemplateDescriptor)
            overridable().OnItemTemplateChanged(old.try_as<Xaml::DataTemplate>(), next.try_as<Xaml::DataTemplate>());
        if (&key == &ItemTemplateSelectorDescriptor)
            overridable().OnItemTemplateSelectorChanged(old.try_as<Controls::DataTemplateSelector>(), next.try_as<Controls::DataTemplateSelector>());
        if (&key == &GroupStyleSelectorDescriptor)
            overridable().OnGroupStyleSelectorChanged(old.try_as<Controls::GroupStyleSelector>(), next.try_as<Controls::GroupStyleSelector>());
        if (&key == &ItemsPanelDescriptor && applied && !Template())
        {
            clear_slots();
            template_child(nullptr);
            template_child(default_content());
        }
        else if (&key == &DisplayMemberPathDescriptor || &key == &ItemTemplateDescriptor ||
            &key == &ItemTemplateSelectorDescriptor || &key == &ItemContainerStyleDescriptor ||
            &key == &ItemContainerStyleSelectorDescriptor || &key == &GroupStyleSelectorDescriptor) refresh_items();
    }

    Xaml::UIElement ItemsControl::default_content()
    {
        Controls::Panel target{ nullptr };
        if (auto blueprint = ItemsPanel())
            if (auto& build = get_self<implementation::ItemsPanelTemplate>(blueprint)->build) target = build();
        if (!target) target = Controls::StackPanel{};
        generate(target);
        return target;
    }

    void ItemsControl::refresh_items()
    {
        if (auto target = panel.get()) generate(target);
        InvalidateMeasure();
    }

    void ItemsControl::clear_slots()
    {
        auto old = std::exchange(slots, {});
        if (auto target = panel.get()) target.Children().Clear();
        for (auto const& slot : old)
            if (slot) overridable().ClearContainerForItemOverride(slot->container.get(), slot->item.get());
    }

    ItemsControl::Container ItemsControl::realize(uint32_t index, bool prepare)
    {
        auto item = Items().GetAt(index);
        if (index < slots.size() && slots[index]) return slots[index]->container.get();
        Container container{ nullptr };
        if (overridable().IsItemItsOwnContainerOverride(item)) container = item.as<Container>();
        else if (!recycled.empty())
        {
            container = recycled.back()->container.get();
            if (auto element = container.try_as<Xaml::UIElement>())
                Media::Animation::implementation::Transition::recycled(element);
            recycled.pop_back();
        }
        else container = overridable().GetContainerForItemOverride();
        if (!container) throw hresult_invalid_argument();
        if (slots.size() <= index) slots.resize(index + 1);
        auto slot = std::make_unique<Slot>(tracking);
        slot->container.set(container);
        slot->item.set(item);
        slots[index] = std::move(slot);
        if (prepare) overridable().PrepareContainerForItemOverride(container, item);
        return container;
    }

    void ItemsControl::generate(Controls::Panel const& target)
    {
        if (refreshing) { refreshAgain = true; return; }
        refreshing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ refreshing };
        do
        {
            refreshAgain = false;
            clear_slots();
            panel.set(target);
            auto children = target.Children();
            auto view = ItemsSource().try_as<Data::ICollectionView>();
            auto grouped = view ? view.CollectionGroups() : nullptr;
            uint32_t index{};
            if (grouped)
            {
                for (auto const& entry : grouped)
                {
                    auto group = entry.as<Data::ICollectionViewGroup>();
                    auto count = group.GroupItems().Size();
                    Controls::GroupStyle style{ nullptr };
                    if (auto selector = GroupStyleSelector()) style = selector.SelectGroupStyle(group.Group(), 0);
                    if (!style && GroupStyle().Size()) style = GroupStyle().GetAt(0);
                    if (style && style.HidesIfEmpty() && !count) continue;
                    Controls::ContentPresenter header;
                    if (style)
                    {
                        header.ContentTemplate(style.HeaderTemplate());
                        header.ContentTemplateSelector(style.HeaderTemplateSelector());
                        if (auto theme = style.HeaderContainerStyle()) header.Style(theme);
                    }
                    header.Content(group.Group());
                    children.Append(header);
                    for (uint32_t i = 0; !refreshAgain && i < count && index < Items().Size(); ++i, ++index)
                    {
                        children.Append(realize(index).as<Visual>());
                        slots[index]->header = header;
                    }
                    if (refreshAgain) break;
                }
            }
            for (; !refreshAgain && index < Items().Size(); ++index) children.Append(realize(index).as<Visual>());
        } while (refreshAgain);
    }

    void ItemsControl::PrepareContainerForItemOverride(Container const& container, Object const& item)
    {
        auto element = container.try_as<Element>();
        if (!element) return;
        auto style = ItemContainerStyle();
        if (!style) if (auto selector = ItemContainerStyleSelector()) style = selector.SelectStyle(item, container);
        if (style) element.Style(style);
        if (container == item) return;
        element.DataContext(item);
        auto apply = [&](auto const& host)
        {
            host.ContentTemplate(ItemTemplate());
            host.ContentTemplateSelector(ItemTemplateSelector());
            host.Content(item_value(item, DisplayMemberPath()));
        };
        if (auto presenter = container.try_as<Controls::ContentPresenter>()) apply(presenter);
        else if (auto control = container.try_as<Controls::ContentControl>()) apply(control);
    }

    void ItemsControl::ClearContainerForItemOverride(Container const& container, Object const& item)
    {
        if (!container || container == item) return;
        if (auto presenter = container.try_as<Controls::ContentPresenter>()) presenter.Content(nullptr);
        else if (auto control = container.try_as<Controls::ContentControl>()) control.Content(nullptr);
        if (auto element = container.try_as<Element>())
            element.ClearValue(Xaml::FrameworkElement::DataContextProperty());
    }

    int32_t ItemsControl::IndexFromContainer(Container const& container)
    {
        for (size_t i = 0; i < slots.size(); ++i)
            if (slots[i] && slots[i]->container.get() == container) return int32_t(i);
        return -1;
    }

    ItemsControl::Object ItemsControl::ItemFromContainer(Container const& container)
    {
        auto index = IndexFromContainer(container);
        return index >= 0 ? slots[index]->item.get() : unset_value();
    }

    ItemsControl::Container ItemsControl::ContainerFromIndex(int32_t index)
    {
        return index >= 0 && size_t(index) < slots.size() && slots[index] ? slots[index]->container.get() : nullptr;
    }

    ItemsControl::Container ItemsControl::ContainerFromItem(Object const& item)
    {
        for (auto const& slot : slots)
            if (slot && same_item(item, slot->item.get())) return slot->container.get();
        return nullptr;
    }

    ItemsControl::Container ItemsControl::GroupHeaderContainerFromItemContainer(Container const& container)
    {
        auto index = IndexFromContainer(container);
        return index >= 0 ? slots[index]->header.get() : nullptr;
    }

    Controls::ItemsControl ItemsControl::GetItemsOwner(Container const& element)
    {
        for (auto current = element.try_as<Visual>(); current; current = node(current).visual_parent())
            if (auto owner = current.try_as<Controls::ItemsControl>()) return owner;
        return nullptr;
    }

    Controls::ItemsControl ItemsControl::ItemsControlFromItemContainer(Container const& container)
    {
        auto child = container.try_as<Visual>();
        auto owner = child ? GetItemsOwner(node(child).visual_parent()) : nullptr;
        return owner && owner.IndexFromContainer(container) >= 0 ? owner : nullptr;
    }

    Controls::Panel ItemsControl::ItemsPanelRoot() { return panel.get(); }

    bool ItemsControl::IsItemItsOwnContainerOverride(Object const& item) { return !!item.try_as<Visual>(); }

    ItemsControl::Container ItemsControl::GetContainerForItemOverride() { return Controls::ContentPresenter{}; }

    void ItemsControl::OnItemsChanged(Object const&) {}

    void ItemsControl::OnItemContainerStyleChanged(Xaml::Style const&, Xaml::Style const&) {}

    void ItemsControl::OnItemContainerStyleSelectorChanged(Controls::StyleSelector const&, Controls::StyleSelector const&) {}

    void ItemsControl::OnItemTemplateChanged(Xaml::DataTemplate const&, Xaml::DataTemplate const&) {}

    void ItemsControl::OnItemTemplateSelectorChanged(Controls::DataTemplateSelector const&, Controls::DataTemplateSelector const&) {}

    void ItemsControl::OnGroupStyleSelectorChanged(Controls::GroupStyleSelector const&, Controls::GroupStyleSelector const&) {}
}
#endif
