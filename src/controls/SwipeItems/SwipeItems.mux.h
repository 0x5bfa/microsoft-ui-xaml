// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SwipeItems.mux.g.h"
#include "runtime/Collections/TrackedVector.h"
#include "runtime/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace swipe_collections = winrt::Windows::Foundation::Collections;

    // The public contract lists IVector. The control also observes mutations
    // through IObservableVector on the same composable object.
    template<class D>
    struct SwipeItems_base<D, Xaml::implementation::DependencyObject> :
        SwipeItems_base<D, Xaml::implementation::DependencyObject, swipe_collections::IObservableVector<Controls::SwipeItem>> {};

    struct SwipeItems : generated::SwipeItemsT<SwipeItems>
    {
        using Item = Controls::SwipeItem;
        using Handler = swipe_collections::VectorChangedEventHandler<Item>;
        using Observable = swipe_collections::IObservableVector<Item>;

        SwipeItems() { items.set(make<mux::runtime::ObjectVector<Item>>()); }
        auto First() { return items.get().First(); }
        auto GetView() { return items.get().GetView(); }
        uint32_t Size() { return items.get().Size(); }
        Item GetAt(uint32_t index) { return items.get().GetAt(index); }
        bool IndexOf(Item const& item, uint32_t& index) { return items.get().IndexOf(item, index); }
        uint32_t GetMany(uint32_t index, array_view<Item> values) { return items.get().GetMany(index, values); }

        void SetAt(uint32_t index, Item const& item)
        {
            items.get().SetAt(index, item);
            notify();
        }
        void InsertAt(uint32_t index, Item const& item)
        {
            validate(Mode(), Size() + 1);
            items.get().InsertAt(index, item);
            notify();
        }
        void Append(Item const& item) { InsertAt(Size(), item); }
        void RemoveAt(uint32_t index)
        {
            items.get().RemoveAt(index);
            notify();
        }
        void RemoveAtEnd() { RemoveAt(Size() - 1); }
        void Clear()
        {
            items.get().Clear();
            notify();
        }
        void ReplaceAll(array_view<Item const> values)
        {
            validate(Mode(), values.size());
            items.get().ReplaceAll(values);
            notify();
        }

        event_token VectorChanged(Handler const& handler) { return events.add(handler); }
        void VectorChanged(event_token const& token) noexcept { events.remove(token); }

    private:
        mux::runtime::tracker_ref<swipe_collections::IVector<Item>> items{ tracking };
        mux::runtime::CollectionEvent<Handler> events{ tracking };

        static void validate(SwipeMode mode, uint32_t count)
        {
            if (mode == SwipeMode::Execute && count > 1)
                throw hresult_invalid_argument(L"Execute items should only have one item.");
        }

        void replacing(Property const& key, Object const& old, Object const& next) override
        {
            DependencyObject::replacing(key, old, next);
            if (&key == &ModeDescriptor) validate(unbox_value<SwipeMode>(next), Size());
        }

        void notify()
        {
            // SwipeItems historically sends a null argument for all edits.
            events.notify(get_strong().as<Observable>(), swipe_collections::IVectorChangedEventArgs{ nullptr });
        }
    };
}
