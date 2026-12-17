// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_PHASING)
    void ItemsRepeater::bind_template(Visual const& child, Object const& data, int32_t index)
    {
        auto component = template_component(child);
        if (!component) return;
        component.Recycle();
        int32_t next = -1;
        component.ProcessBindings(data, index, 0, next);
        if (next <= 0 || template_component(child) != component) return;

        for (auto& entry : entries)
        {
            if (entry->element.get() != child || entry->binding) continue;
            auto binding = std::make_unique<Binding>(tracking);
            binding->component.set(component);
            binding->data.set(data);
            binding->phase = next;
            entry->binding = std::move(binding);
            schedule_phase();
            break;
        }
    }

    void ItemsRepeater::schedule_phase()
    {
        if (phasePending) return;
        scheduler.enqueue([weak = get_weak()]
        {
            if (auto owner = weak.get()) return owner->process_phase();
            return false;
        });
        phasePending = true;
    }

    bool ItemsRepeater::process_phase()
    {
        Rect window{ 0, 0, INFINITY, INFINITY };
        if (auto typed = context.get().try_as<Controls::VirtualizingLayoutContext>())
        {
            window = typed.VisibleRect();
            auto origin = typed.LayoutOrigin();
            window.X -= origin.X;
            window.Y -= origin.Y;
        }

        Entry* selected{};
        std::pair<bool, int32_t> priority;
        for (auto const& entry : entries)
        {
            if (!entry->binding) continue;
            auto bounds = node(entry->element.get()).layoutSlot;
            bool outsideWindow = bounds.X + bounds.Width < window.X || bounds.Y + bounds.Height < window.Y ||
                bounds.X > window.X + window.Width || bounds.Y > window.Y + window.Height;
            std::pair candidate{ outsideWindow, entry->binding->phase };
            if (!selected || candidate < priority)
            {
                priority = candidate;
                selected = entry.get();
            }
        }
        if (!selected)
        {
            phasePending = false;
            return false;
        }

        // ProcessBindings can synchronously recycle the element or replace the source.
        auto child = selected->element.get();
        auto binding = std::move(selected->binding);
        auto component = binding->component.get();
        if (template_component(child) != component) return true;
        int32_t next = -1;
        component.ProcessBindings(binding->data.get(), -1, binding->phase, next);
        if (next > 0 && next <= binding->phase)
            throw hresult_error(E_FAIL, L"Phases are required to be monotonically increasing.");
        for (auto& entry : entries)
        {
            if (entry.get() != selected || entry->element.get() != child || entry->binding) continue;
            if (next > 0)
            {
                binding->phase = next;
                entry->binding = std::move(binding);
            }
            child.Measure(node(child).availableSize);
            break;
        }
        return true;
    }
#elif defined(WINUI_XAML_FROM_TRANSITIONS)
    void ItemsRepeater::set_provider(Provider const& provider)
    {
        if (transitions.get() == provider) return;
        completed.revoke();
        transitions.set(provider);
        if (provider)
            completed = provider.TransitionCompleted(auto_revoke, [weak = get_weak()](auto const&, auto const& args)
            {
                if (auto owner = weak.get()) owner->finish_removal(args.Transition());
            });

        // Completions from the old provider can no longer reach us.
        std::vector<std::unique_ptr<Entry>> abandoned;
        abandoned.swap(removing);
        for (auto& entry : abandoned) release_element(std::move(entry));
    }

    void ItemsRepeater::finish_removal(Controls::ItemCollectionTransition const& transition)
    {
        if (transition.Operation() != Operation::Remove) return;
        auto found = std::find_if(removing.begin(), removing.end(),
            [&](auto const& entry) { return entry->removal.get() == transition; });
        if (found == removing.end()) return;
        auto entry = std::move(*found);
        removing.erase(found);
        release_element(std::move(entry));
        InvalidateArrange();
    }

    void ItemsRepeater::queue_transitions()
    {
        auto provider = transitions.get();
        auto reasons = std::exchange(changes, Trigger{});
        auto added = reasons & (Trigger::CollectionChangeAdd | Trigger::CollectionChangeReset | Trigger::LayoutTransition);
        std::vector<Controls::ItemCollectionTransition> pending;
        for (auto const& entry : entries)
        {
            auto element = entry->element.get();
            auto slot = node(element).layoutSlot;
            if (provider)
            {
                if (entry->prepared && added != Trigger{})
                    pending.push_back(make<ItemCollectionTransition>(provider, element, Operation::Add, added));
                else if (entry->slot && *entry->slot != slot)
                    pending.push_back(make<ItemCollectionTransition>(provider, element, Operation::Move,
                        reasons == Trigger{} ? Trigger::LayoutTransition : reasons, *entry->slot, slot));
            }
            entry->prepared = false;
            entry->slot = slot;
        }
        // ShouldAnimateCore is overridable. Do not iterate the realization list
        // while calling out to the application.
        for (auto const& value : pending) provider.QueueTransition(value);
    }
#elif defined(WINUI_XAML_FROM_VIEWPORT)
    void ItemsRepeater::replacing(Property const& key, Object const& old, Object const& next)
    {
        FrameworkElement::replacing(key, old, next);
        if ((measuring || arranging) &&
            (&key == &ItemsSourceDescriptor || &key == &ItemTemplateDescriptor || &key == &LayoutDescriptor))
            throw hresult_error(E_FAIL, L"Cannot change the source, template or layout during layout.");
        if (&key == &HorizontalCacheLengthDescriptor || &key == &VerticalCacheLengthDescriptor)
        {
            auto length = unbox_value<double>(next);
            if (!std::isfinite(length) || length < 0) throw hresult_invalid_argument();
        }
    }

    Controls::IScrollAnchorProvider ItemsRepeater::anchor_provider()
    {
        return scrollers.empty() ? nullptr : scrollers.front().owner.get().try_as<Controls::IScrollAnchorProvider>();
    }

    void ItemsRepeater::disconnect_scrollers()
    {
        auto provider = anchor_provider();
        for (auto const& item : entries)
            if (std::exchange(item->registered, false) && provider)
                provider.UnregisterAnchorCandidate(item->element.get());
        scrollers.clear();
        anchorRendering.revoke();
        bringTarget = nullptr;
        cache = {};
    }

    void ItemsRepeater::changing_root(bool live)
    {
        if (!live)
        {
            disconnect_scrollers();
            madeAnchor = nullptr;
            outside = false;
        }
        FrameworkElement::changing_root(live);
    }

    void ItemsRepeater::register_candidates()
    {
        auto provider = anchor_provider();
        if (!provider) return;
        auto target = bringTarget.get();
        for (auto const& item : entries)
        {
            auto element = item->element.get();
            bool candidate = !target || element == target;
            if (candidate == item->registered) continue;
            if (candidate) provider.RegisterAnchorCandidate(element);
            else provider.UnregisterAnchorCandidate(element);
            item->registered = candidate;
        }
    }

    void ItemsRepeater::release_anchor_on_render()
    {
        if (anchorRendering) return;
        anchorRendering = Media::CompositionTarget::Rendering(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get())
            {
                owner->anchorRendering.revoke();
                owner->bringTarget = nullptr;
                owner->madeAnchor = nullptr;
                // Once the final scroll offset is known, measure again with the
                // actual viewport instead of positioning the anchor at its origin.
                if (std::exchange(owner->outside, false)) owner->InvalidateMeasure();
                owner->register_candidates();
            }
        });
    }

    void ItemsRepeater::OnBringIntoViewRequested(Xaml::BringIntoViewRequestedEventArgs const& args)
    {
        if (args.Handled() || scrollers.empty()) return;
        auto target = args.TargetElement();
        if (target == self()) return;
        while (target && node(target).visual_parent() != self()) target = node(target).visual_parent();
        if (!target || GetElementIndex(target) < 0) return;

        // Animating across disconnected ranges would expose unrealized items.
        if (outside && target == madeAnchor.get()) args.AnimationDesired(false);
        bringTarget = target;
        release_anchor_on_render();
        register_candidates();
    }

    void ItemsRepeater::update_viewport(Controls::VirtualizingLayoutContext const& typed)
    {
        auto state = get_self<VirtualizingLayoutContext>(typed);
        Visuals parents;
        for (auto parent = visual_parent(); parent; parent = node(parent).visual_parent())
        {
            // ScrollView delegates scrolling and anchor registration to its template part.
            // Observe that part once, including when a ScrollPresenter is used on its own.
            if (parent.try_as<Controls::ScrollViewer>() || parent.try_as<Primitives::ScrollPresenter>())
                parents.push_back(parent);
        }

        if (!std::equal(scrollers.begin(), scrollers.end(), parents.begin(), parents.end(),
            [](auto const& item, auto const& parent) { return item.owner.get() == parent; }))
        {
            disconnect_scrollers();
            auto invalidate = [weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->InvalidateMeasure();
            };
            for (auto const& parent : parents)
            {
                auto& item = scrollers.emplace_back();
                item.owner = parent;
                item.size = parent.as<Element>().SizeChanged(auto_revoke, invalidate);
                if (auto viewer = parent.try_as<Controls::ScrollViewer>())
                    item.viewer = viewer.ViewChanged(auto_revoke, invalidate);
                else
                    item.presenter = parent.as<Primitives::ScrollPresenter>().ViewChanged(auto_revoke, invalidate);
            }
        }

        Rect window{ 0, 0, INFINITY, INFINITY };
        bool first = true;
        for (auto const& parent : parents)
        {
            Rect view{};
            Visual content{ nullptr };
            if (auto viewer = parent.try_as<Controls::ScrollViewer>())
            {
                content = viewer.Content().try_as<Visual>();
                view = get_self<ScrollViewer>(viewer)->viewport;
            }
            else
            {
                auto part = parent.as<Primitives::ScrollPresenter>();
                content = part.Content();
                auto zoom = part.ZoomFactor();
                auto available = node(parent).availableSize;
                view = { float(part.HorizontalOffset()) / zoom, float(part.VerticalOffset()) / zoom,
                    (part.ViewportWidth() > 0 ? float(part.ViewportWidth()) : available.Width) / zoom,
                    (part.ViewportHeight() > 0 ? float(part.ViewportHeight()) : available.Height) / zoom };
            }
            // Offsets are in zoomed coordinates. Project from the content root so a
            // stale arrange offset does not get subtracted again during a view change.
            if (content && content != self() && std::isfinite(view.Width) && std::isfinite(view.Height))
                view = content.TransformToVisual(self()).TransformBounds(view);
            if (first)
            {
                window = view;
                first = false;
            }
            else
            {
                auto right = std::min(window.X + window.Width, view.X + view.Width);
                auto bottom = std::min(window.Y + window.Height, view.Y + view.Height);
                window.X = std::max(window.X, view.X);
                window.Y = std::max(window.Y, view.Y);
                window.Width = std::max(0.f, right - window.X);
                window.Height = std::max(0.f, bottom - window.Y);
            }
        }

        auto anchor = madeAnchor.get();
        if (anchor && outside) window.X = window.Y = 0;
        else if (!parents.empty())
        {
            window.X += state->origin.X;
            window.Y += state->origin.Y;
        }
        if (!anchor)
            if (auto provider = anchor_provider())
            {
                anchor = provider.CurrentAnchor();
                while (anchor && node(anchor).visual_parent() != self()) anchor = node(anchor).visual_parent();
            }
        state->anchor = anchor ? GetElementIndex(anchor) : -1;
        state->viewport = window;
        auto previous = state->realization;
        Rect next{ window.X - cache.Width, window.Y - cache.Height,
            window.Width + 2 * cache.Width, window.Height + 2 * cache.Height };
        // A distant jump starts with the visible items and grows its own cache.
        if (previous.Width <= 0 || previous.Height <= 0 || next.Width <= 0 || next.Height <= 0 ||
            previous.X + previous.Width <= next.X || previous.Y + previous.Height <= next.Y ||
            next.X + next.Width <= previous.X || next.Y + next.Height <= previous.Y)
        {
            cache = {};
            next = window;
        }
        state->realization = next;
    }

    void ItemsRepeater::after_arrange(Size extent)
    {
        auto typed = context.get().try_as<Controls::VirtualizingLayoutContext>();
        if (!typed || scrollers.empty())
        {
            madeAnchor = nullptr;
            outside = false;
            return;
        }
        if (madeAnchor.get()) release_anchor_on_render();
        register_candidates();

        auto state = get_self<VirtualizingLayoutContext>(typed);
        auto view = state->viewport;
        auto grow = [](float offset, float length, float available, double factor, float current)
        {
            if (!std::isfinite(length)) return 0.f;
            auto reach = std::max(offset, available - offset - length);
            auto target = std::max(0.f, std::min(float(factor * length / 2), reach));
            return std::min(current + 40.f, target);
        };
        Size next{
            grow(view.X - state->origin.X, view.Width, extent.Width, HorizontalCacheLength(), cache.Width),
            grow(view.Y - state->origin.Y, view.Height, extent.Height, VerticalCacheLength(), cache.Height)
        };
        if (next == cache || cachePending) return;
        cache = next;
        if (auto queue = DispatcherQueue())
            cachePending = queue.TryEnqueue(UI::Dispatching::DispatcherQueuePriority::Low, [weak = get_weak()]
            {
                if (auto owner = weak.get())
                {
                    owner->cachePending = false;
                    owner->InvalidateMeasure();
                }
            });
    }
#else
#include "xaml/Microsoft.UI.Private.Controls/MUXControlsTestHooks/ControlTrace.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeater.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransition.h"
#include "xaml/Microsoft.UI.Private.Controls/RepeaterTestHooks/RepeaterTestHooks.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeaterElementClearingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeaterElementIndexChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsRepeater/ItemsRepeaterElementPreparedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Layout/LayoutContext.h"
#include "xaml/Microsoft.UI.Xaml.Controls/VirtualizingLayout/VirtualizingLayoutContext.h"
#include "xaml/Microsoft.UI.Xaml/FrameworkElement/FrameworkElement.h"
#include "xaml/hosting/Host.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"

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

    double ItemsRepeater::DefaultHorizontalCacheLength() { return 2; }

    double ItemsRepeater::DefaultVerticalCacheLength() { return 2; }

    Controls::ItemsSourceView ItemsRepeater::ItemsSourceView() { return source.get(); }

    ItemsRepeater::Peer ItemsRepeater::OnCreateAutomationPeer()
    {
        return Automation::Peers::RepeaterAutomationPeer(self().as<Controls::ItemsRepeater>());
    }
}
#endif
