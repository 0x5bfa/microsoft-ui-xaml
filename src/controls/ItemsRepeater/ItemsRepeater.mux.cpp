// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ItemsRepeater/ItemsRepeater.mux.h"
#include "controls/ItemsRepeaterElementClearingEventArgs/ItemsRepeaterElementClearingEventArgs.mux.h"
#include "controls/ItemsRepeaterElementIndexChangedEventArgs/ItemsRepeaterElementIndexChangedEventArgs.mux.h"
#include "controls/ItemsRepeaterElementPreparedEventArgs/ItemsRepeaterElementPreparedEventArgs.mux.h"
#include "controls/LayoutContext/LayoutContext.mux.h"
#include "controls/ScrollViewer/ScrollViewer.mux.h"
#include "controls/VirtualizingLayoutContext/VirtualizingLayoutContext.mux.h"
#include "runtime/FrameworkElement/FrameworkElement.mux.h"
#include "runtime/WinRT/Host.h"
#include "controls/ItemsControl/ItemValues.h"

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
            disconnect_layout();
        }
        catch (...) { /* Sources can disconnect before the UI thread exits. */ }
    }

    ItemsRepeater::Visuals ItemsRepeater::children()
    {
        Visuals result;
        for (auto& entry : entries) result.push_back(entry->element.get());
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
        auto value = realize(index, Options::None);
        if (auto typed = context.get().try_as<Controls::VirtualizingLayoutContext>())
            get_self<VirtualizingLayoutContext>(typed)->anchor = index;
        return value;
    }

    Xaml::UIElement ItemsRepeater::realize(int32_t index, Options options)
    {
        auto view = ItemsSourceView();
        if (!view || index < 0 || index >= view.Count()) throw hresult_out_of_bounds();
        bool pinned = (options & Options::SuppressAutoRecycle) != Options::None;
        if ((options & Options::ForceCreate) == Options::None)
            for (auto& entry : entries)
                if (entry->index == index)
                {
                    entry->requested = true;
                    entry->pinned |= pinned;
                    return entry->element.get();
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
        validate_child(child);
        auto entry = std::make_unique<Entry>(tracking);
        entry->element.set(child);
        entry->factory.set(factory);
        entry->index = index;
        entry->requested = true;
        entry->pinned = pinned;
        auto position = std::upper_bound(entries.begin(), entries.end(), index,
            [](int32_t key, auto const& element) { return key < element->index; });
        entries.insert(position, std::move(entry));
        adopt(child);
        using Args = Controls::ItemsRepeaterElementPreparedEventArgs;
        raise<RepeaterHandler<Args>>(L"Microsoft.UI.Xaml.Controls.ItemsRepeater.ElementPrepared",
            self().as<Controls::ItemsRepeater>(), make<ItemsRepeaterElementPreparedEventArgs>(child, index));
        return child;
    }

    void ItemsRepeater::recycle(Visual const& element)
    {
        auto found = std::find_if(entries.begin(), entries.end(),
            [&](auto const& entry) { return entry->element.get() == element; });
        if (found == entries.end()) return;
        auto entry = std::move(*found);
        entries.erase(found);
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
        for (auto const& element : children()) recycle(element);
    }

    void ItemsRepeater::collection_changed(Interop::NotifyCollectionChangedEventArgs const& args)
    {
        using Action = Interop::NotifyCollectionChangedAction;
        auto action = args.Action();
        if (action == Action::Reset) clear();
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
            for (auto const& child : obsolete) recycle(child);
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
        if (active.get()) { disconnect_layout(); clear(); }
        if (!layout) return;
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
    }

    void ItemsRepeater::replaced(Property const& key, Object const& old, Object const& next)
    {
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
                Interop::NotifyCollectionChangedAction::Reset, nullptr, nullptr, -1, -1));
        }
        else if (&key == &ItemTemplateDescriptor)
        {
            // The layout also holds realized elements. Discard its index map before
            // the previous factory receives those elements for recycling.
            if (active.get()) change_layout(Layout());
            else clear();
        }
        else if (&key == &LayoutDescriptor) change_layout(Layout());
        InvalidateMeasure();
    }

    ItemsRepeater::Size ItemsRepeater::MeasureOverride(Size const& available)
    {
        auto layout = Layout();
        if (!layout) return {};
        if (active.get() != layout) change_layout(layout);
        for (auto& entry : entries) entry->requested = false;
        auto ctx = context.get();
        if (auto typed = ctx.try_as<Controls::VirtualizingLayoutContext>())
        {
            auto state = get_self<VirtualizingLayoutContext>(typed);
            Rect rect{ 0, 0, INFINITY, INFINITY };
            for (auto parent = visual_parent(); parent; parent = node(parent).visual_parent())
                if (auto scroll = parent.try_as<Controls::ScrollViewer>())
                {
                    rect = get_self<ScrollViewer>(scroll)->viewport;
                    break;
                }
            state->viewport = rect;
            auto expand = [](float& offset, float& length, double cacheLength)
            {
                if (!std::isfinite(length)) return;
                auto cache = std::max(0.f, float(cacheLength) * length / 2);
                length += cache + std::min(cache, offset);
                offset = std::max(0.f, offset - cache);
            };
            expand(rect.X, rect.Width, HorizontalCacheLength());
            expand(rect.Y, rect.Height, VerticalCacheLength());
            state->realization = rect;
        }
        auto size = layout.Measure(ctx, available);
        Visuals unused;
        for (auto& entry : entries)
            if (!entry->requested && !entry->pinned) unused.push_back(entry->element.get());
        for (auto& child : unused) recycle(child);
        return size;
    }

    ItemsRepeater::Size ItemsRepeater::ArrangeOverride(Size const& available)
    {
        auto layout = active.get();
        return layout ? layout.Arrange(context.get(), available) : available;
    }

    void ItemsRepeater::paint(Surface& dst, Rect const& bounds, double alpha)
    {
        if (auto brush = Background())
            dst.box(bounds, brush, nullptr, {}, alpha, {}, Controls::BackgroundSizing::InnerBorderEdge);
    }
}
