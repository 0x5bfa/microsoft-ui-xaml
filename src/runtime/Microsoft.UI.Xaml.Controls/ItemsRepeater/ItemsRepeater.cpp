// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeater.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransition.h"
#include "runtime/Microsoft.UI.Private.Controls/RepeaterTestHooks/RepeaterTestHooks.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeaterElementClearingEventArgs.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeaterElementIndexChangedEventArgs.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeaterElementPreparedEventArgs.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Layout/LayoutContext.h"
#include "runtime/Microsoft.UI.Xaml.Controls/VirtualizingLayout/VirtualizingLayoutContext.h"
#include "runtime/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    template<class T>
    using RepeaterHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::ItemsRepeater, T>;

    ItemsRepeater::ItemsRepeater()
    {
        initialize(LayoutDescriptor, Controls::StackLayout{});
    }

    ItemsRepeater::~ItemsRepeater()
    {
        try
        {
            if (collectionToken) source.get().CollectionChanged(collectionToken);
            completed.revoke();
            disconnect_scrollers();
            disconnect_layout();
        }
        catch (...) { /* Sources can disconnect before the UI thread exits. */ }
    }

    ItemsRepeater::Visuals ItemsRepeater::children()
    {
        Visuals result;
        for (auto& entry : entries) result.push_back(entry->element.get());
        for (auto& entry : removing) result.push_back(entry->element.get());
        for (auto& item : resetPool) result.push_back(item.second->element.get());
        return result;
    }

    int32_t ItemsRepeater::GetElementIndex(Visual const& element)
    {
        for (auto& entry : entries)
            if (entry->element.get() == element) return entry->index;
        return -1;
    }

    Xaml::UIElement ItemsRepeater::TryGetElement(int32_t index)
    {
        for (auto& entry : entries)
            if (entry->index == index) return entry->element.get();
        return nullptr;
    }

    Xaml::UIElement ItemsRepeater::GetOrCreateElement(int32_t index)
    {
        mux::runtime::trace_control(*this, L"ItemsRepeater", L"GetOrCreateElement", true);
        auto view = ItemsSourceView();
        if (!view) throw hresult_error(E_FAIL, L"ItemsSource doesn't have a value");
        if (index < 0 || index >= view.Count()) throw hresult_invalid_argument();
        // NonVirtualizingLayoutContext uses this path to enumerate its children.
        if ((measuring || arranging) && context.get().try_as<Controls::VirtualizingLayoutContext>())
            throw hresult_error(E_FAIL, L"GetOrCreateElement invocation is not allowed during layout.");
        auto value = TryGetElement(index);
        bool disconnected = !value;
        if (!value)
        {
            if (!Layout()) throw hresult_error(E_FAIL, L"Cannot make an anchor without a layout.");
            value = realize(index, Options::None);
            value.Measure({ INFINITY, INFINITY });
        }
        if (!measuring && !arranging)
        {
            outside = disconnected || (outside && madeAnchor.get() == value);
            madeAnchor = value;
            InvalidateMeasure();
        }
        return value;
    }

    Xaml::UIElement ItemsRepeater::realize(int32_t index, Options options)
    {
        auto view = ItemsSourceView();
        if (!view || index < 0 || index >= view.Count()) throw hresult_out_of_bounds();
        bool pinned = (options & Options::SuppressAutoRecycle) != Options::None;
        if ((options & Options::ForceCreate) == Options::None || madeAnchor.get() || !ItemTemplate())
            for (auto& entry : entries)
                if (entry->index == index && ((options & Options::ForceCreate) == Options::None ||
                    entry->element.get() == madeAnchor.get() || !ItemTemplate()))
                {
                    entry->requested = true;
                    entry->pinned |= pinned;
                    return entry->element.get();
                }

        std::optional<hstring> key;
        if (view.HasKeyIndexMapping())
        {
            key = view.KeyFromIndex(index);
            auto previous = resetPool.find(std::wstring_view(*key));
            if (previous != resetPool.end())
            {
                auto entry = std::move(previous->second);
                resetPool.erase(previous);
                auto child = entry->element.get();
                auto old = std::exchange(entry->index, index);
                entry->requested = true;
                entry->pinned |= pinned;
                if (entry->binding) schedule_phase();
                insert_entry(std::move(entry));
                if (old != index)
                {
                    using Args = Controls::ItemsRepeaterElementIndexChangedEventArgs;
                    raise<RepeaterHandler<Args>>(L"Microsoft.UI.Xaml.Controls.ItemsRepeater.ElementIndexChanged",
                        self().as<Controls::ItemsRepeater>(), make<ItemsRepeaterElementIndexChangedEventArgs>(child, old, index));
                }
                return child;
            }
        }

        auto data = view.GetAt(index);
        auto blueprint = ItemTemplate();
        auto factory = blueprint.try_as<Xaml::IElementFactory>();
        Visual child{ nullptr };
        if (factory)
        {
            Xaml::ElementFactoryGetArgs args;
            args.Data(data);
            args.Parent(self());
            UI::Private::Controls::implementation::RepeaterTestHooks::SetElementFactoryElementIndex(index);
            child = factory.GetElement(args);
            if (auto element = child.try_as<Element>()) element.DataContext(data);
        }
        else if (blueprint) throw hresult_invalid_argument(L"ItemTemplate must implement IElementFactory.");
        else if (auto visual = data.try_as<Visual>()) child = visual;
        else
        {
            Controls::TextBlock text;
            text.DataContext(data);
            text.Text(mux::runtime::item_text(data));
            child = text;
        }
        if (!child) throw hresult_illegal_method_call(L"The item factory returned no element.");
        // A reset may immediately reuse an item that supplies its own UIElement.
        for (auto it = removing.begin(); it != removing.end(); ++it)
            if ((*it)->element.get() == child)
            {
                auto previous = std::move(*it);
                removing.erase(it);
                release_element(std::move(previous));
                break;
            }
        validate_child(child);
        auto entry = std::make_unique<Entry>(tracking);
        entry->element.set(child);
        entry->factory.set(factory);
        entry->index = index;
        entry->key = std::move(key);
        entry->requested = true;
        entry->prepared = true;
        entry->pinned = pinned;
        insert_entry(std::move(entry));
        adopt(child);
        using Args = Controls::ItemsRepeaterElementPreparedEventArgs;
        raise<RepeaterHandler<Args>>(L"Microsoft.UI.Xaml.Controls.ItemsRepeater.ElementPrepared",
            self().as<Controls::ItemsRepeater>(), make<ItemsRepeaterElementPreparedEventArgs>(child, index));
        if (factory && data != child) bind_template(child, data, index);
        return child;
    }

    void ItemsRepeater::insert_entry(std::unique_ptr<Entry> entry)
    {
        auto position = std::upper_bound(entries.begin(), entries.end(), entry->index,
            [](int32_t index, auto const& element) { return index < element->index; });
        entries.insert(position, std::move(entry));
    }

    void ItemsRepeater::recycle(Visual const& element)
    {
        mux::runtime::trace_control(*this, L"ItemsRepeater", L"RecycleElement", true);
        auto found = std::find_if(entries.begin(), entries.end(),
            [&](auto const& entry) { return entry->element.get() == element; });
        if (found == entries.end()) return;
        if (switchingLayout || element == madeAnchor.get()) return;
        auto entry = std::move(*found);
        entries.erase(found);
        recycle_entry(std::move(entry));
    }

    void ItemsRepeater::recycle_entry(std::unique_ptr<Entry> entry)
    {
        auto element = entry->element.get();
        entry->binding.reset();
        if (entry->registered)
            if (auto provider = anchor_provider()) provider.UnregisterAnchorCandidate(element);
        auto reasons = changes & (Trigger::CollectionChangeRemove | Trigger::CollectionChangeReset);
        if (auto provider = transitions.get(); provider && entry->slot && reasons != Trigger{})
        {
            auto transition = make<ItemCollectionTransition>(provider, element, Operation::Remove, reasons);
            if (provider.ShouldAnimate(transition))
            {
                entry->removal = transition;
                removing.push_back(std::move(entry));
                try { provider.QueueTransition(transition); }
                catch (...) { finish_removal(transition); throw; }
                return;
            }
        }
        release_element(std::move(entry));
    }

    void ItemsRepeater::release_element(std::unique_ptr<Entry> entry)
    {
        auto element = entry->element.get();
        using Args = Controls::ItemsRepeaterElementClearingEventArgs;
        raise<RepeaterHandler<Args>>(L"Microsoft.UI.Xaml.Controls.ItemsRepeater.ElementClearing",
            self().as<Controls::ItemsRepeater>(), make<ItemsRepeaterElementClearingEventArgs>(element));
        orphan(element);
        if (auto factory = entry->factory.get())
        {
            Xaml::ElementFactoryRecycleArgs args;
            args.Element(element);
            args.Parent(self());
            factory.RecycleElement(args);
        }
    }

    void ItemsRepeater::clear()
    {
        madeAnchor = nullptr;
        discard_reset_elements();
        Visuals realized;
        for (auto const& entry : entries) realized.push_back(entry->element.get());
        for (auto const& element : realized) recycle(element);
    }

    void ItemsRepeater::retain_keyed_elements()
    {
        // CollectionChanged runs after the source has reset. Use the keys
        // recorded at realization instead of asking for their former indices.
        std::map<std::wstring, std::unique_ptr<Entry>, std::less<>> retained;
        for (auto const& entry : entries)
        {
            if (!entry->key) continue;
            auto key = std::wstring_view(*entry->key);
            if (resetPool.contains(key) || !retained.try_emplace(std::wstring(key), nullptr).second)
                throw hresult_error(E_FAIL, L"The item source returned duplicate keys.");
        }

        madeAnchor = nullptr;
        auto previous = std::exchange(entries, {});
        for (auto& entry : previous)
        {
            if (entry->key) retained.find(std::wstring_view(*entry->key))->second = std::move(entry);
        }
        resetPool.merge(retained);
        for (auto& entry : previous)
            if (entry) recycle_entry(std::move(entry));
    }

    void ItemsRepeater::discard_reset_elements()
    {
        auto previous = std::exchange(resetPool, {});
        for (auto& item : previous) recycle_entry(std::move(item.second));
    }

    void ItemsRepeater::collection_changed(Interop::NotifyCollectionChangedEventArgs const& args, bool sourceChanged)
    {
        mux::runtime::trace_control(*this, L"ItemsRepeater", L"OnItemsSourceChanged");
        using Action = Interop::NotifyCollectionChangedAction;
        auto action = args.Action();
        switch (action)
        {
        case Action::Add: changes |= Trigger::CollectionChangeAdd; break;
        case Action::Remove: changes |= Trigger::CollectionChangeRemove; break;
        case Action::Reset: changes |= Trigger::CollectionChangeReset; break;
        case Action::Replace: changes |= Trigger::CollectionChangeAdd | Trigger::CollectionChangeRemove; break;
        default: break;
        }
        if (action == Action::Reset)
        {
            auto view = ItemsSourceView();
            if (!sourceChanged && active.get() && view && view.HasKeyIndexMapping()) retain_keyed_elements();
            else clear();
        }
        else
        {
            int32_t from = args.OldStartingIndex(), to = args.NewStartingIndex();
            int32_t removed = args.OldItems() ? int32_t(args.OldItems().Size()) : 0;
            int32_t added = args.NewItems() ? int32_t(args.NewItems().Size()) : 0;
            Visuals obsolete;
            std::vector<std::tuple<Visual, int32_t, int32_t>> shifted;
            for (auto& entry : entries)
            {
                auto old = entry->index, next = old;
                if (from >= 0 && old >= from && old < from + removed)
                {
                    if (action != Action::Move) { obsolete.push_back(entry->element.get()); continue; }
                    next = to + old - from;
                }
                else
                {
                    if (from >= 0 && old >= from + removed) next -= removed;
                    if (to >= 0 && next >= to) next += added;
                }
                if (old != next)
                {
                    entry->index = next;
                    shifted.emplace_back(entry->element.get(), old, next);
                }
            }
            std::stable_sort(entries.begin(), entries.end(), [](auto const& a, auto const& b) { return a->index < b->index; });
            for (auto const& child : obsolete)
            {
                if (child == madeAnchor.get()) madeAnchor = nullptr;
                recycle(child);
            }
            using Args = Controls::ItemsRepeaterElementIndexChangedEventArgs;
            for (auto const& [child, old, next] : shifted)
                raise<RepeaterHandler<Args>>(L"Microsoft.UI.Xaml.Controls.ItemsRepeater.ElementIndexChanged",
                    self().as<Controls::ItemsRepeater>(), make<ItemsRepeaterElementIndexChangedEventArgs>(child, old, next));
        }
        if (auto layout = active.get().try_as<Controls::IVirtualizingLayoutOverrides>())
            layout.OnItemsChangedCore(context.get().as<Controls::VirtualizingLayoutContext>(), ItemsSourceView(), args);
        InvalidateMeasure();
    }

    void ItemsRepeater::disconnect_layout()
    {
        if (auto old = active.get())
        {
            old.MeasureInvalidated(measureToken);
            old.ArrangeInvalidated(arrangeToken);
            old.UninitializeForContext(context.get());
            get_self<LayoutContext>(context.get())->repeater = {};
            context.set(nullptr);
            active.set(nullptr);
        }
    }

    void ItemsRepeater::change_layout(Controls::Layout const& layout)
    {
        if (active.get())
        {
            disconnect_scrollers();
            // A new layout may reuse the same containers. Recycle the ones it
            // does not request after measure, retaining previous slots for moves.
            switchingLayout = !!layout && active.get() != layout;
            try { disconnect_layout(); }
            catch (...) { switchingLayout = false; throw; }
            if (std::exchange(switchingLayout, false))
            {
                for (auto& entry : entries) entry->pinned = false;
                changes |= Trigger::LayoutTransition;
            }
            else clear();
        }
        if (!layout)
        {
            if (!explicitProvider) set_provider(nullptr);
            return;
        }
        Controls::LayoutContext next{ nullptr };
        if (layout.try_as<Controls::VirtualizingLayout>()) next = Controls::VirtualizingLayoutContext{};
        else next = Controls::NonVirtualizingLayoutContext{};
        get_self<LayoutContext>(next)->repeater = self().as<Controls::ItemsRepeater>();
        context.set(next);
        active.set(layout);
        measureToken = layout.MeasureInvalidated([weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->InvalidateMeasure();
        });
        arrangeToken = layout.ArrangeInvalidated([weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->InvalidateArrange();
        });
        layout.InitializeForContext(next);
        if (!explicitProvider) set_provider(layout.as<Controls::ILayoutOverrides>().CreateDefaultItemTransitionProvider());
    }

    void ItemsRepeater::replaced(Property const& key, Object const& old, Object const& next)
    {
        mux::runtime::trace_control(*this, L"ItemsRepeater", L"OnPropertyChanged", true, key.name);
        FrameworkElement::replaced(key, old, next);
        if (&key == &ItemsSourceDescriptor)
        {
            auto view = next.try_as<Controls::ItemsSourceView>();
            if (!view && next) view = Controls::ItemsSourceView(next);
            if (collectionToken) source.get().CollectionChanged(std::exchange(collectionToken, event_token{}));
            source.set(view);
            if (view)
                collectionToken = view.CollectionChanged([weak = get_weak()](auto const&, auto const& args)
                {
                    if (auto owner = weak.get()) owner->collection_changed(args);
                });
            collection_changed(Interop::NotifyCollectionChangedEventArgs(
                Interop::NotifyCollectionChangedAction::Reset, nullptr, nullptr, -1, -1), true);
        }
        else if (&key == &ItemTemplateDescriptor)
        {
            // The layout also holds realized elements. Discard its index map before
            // the previous factory receives those elements for recycling.
            if (active.get()) change_layout(Layout());
            else clear();
        }
        else if (&key == &LayoutDescriptor) change_layout(Layout());
        else if (&key == &ItemTransitionProviderDescriptor)
        {
            explicitProvider = true;
            set_provider(ItemTransitionProvider());
        }
        else if (&key == &HorizontalCacheLengthDescriptor || &key == &VerticalCacheLengthDescriptor) cache = {};
        InvalidateMeasure();
    }

    ItemsRepeater::Size ItemsRepeater::MeasureOverride(Size const& available)
    {
        mux::runtime::trace_control(*this, L"ItemsRepeater", L"MeasureOverride");
        auto layout = Layout();
        if (!layout) return {};
        if (active.get() != layout) change_layout(layout);
        for (auto& entry : entries) entry->requested = false;
        auto ctx = context.get();
        if (auto typed = ctx.try_as<Controls::VirtualizingLayoutContext>())
            update_viewport(typed);
        auto size = layout.Measure(ctx, available);
        Visuals unused;
        for (auto& entry : entries)
            if (!entry->requested && !entry->pinned) unused.push_back(entry->element.get());
        for (auto& child : unused) recycle(child);
        return size;
    }

    ItemsRepeater::Size ItemsRepeater::ArrangeOverride(Size const& available)
    {
        mux::runtime::trace_control(*this, L"ItemsRepeater", L"ArrangeOverride", true);
        auto layout = active.get();
        if (!layout) return available;
        auto size = layout.Arrange(context.get(), available);
        discard_reset_elements();
        queue_transitions();
        after_arrange(size);
        return size;
    }

    void ItemsRepeater::paint(Surface& dst, Rect const& bounds, double alpha)
    {
        if (auto brush = Background())
            dst.box(bounds, brush, nullptr, {}, alpha, {}, Controls::BackgroundSizing::InnerBorderEdge);
    }
}
