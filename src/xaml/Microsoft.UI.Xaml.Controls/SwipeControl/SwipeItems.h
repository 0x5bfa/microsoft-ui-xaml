// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SwipeItems.mux.g.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace swipe_collections = winrt::Windows::Foundation::Collections;

    // The public contract lists IVector. The control also observes mutations
    // through IObservableVector on the same composable object.
    struct SwipeItems : generated::SwipeItemsT<SwipeItems, swipe_collections::IObservableVector<Controls::SwipeItem>>
    {
        using Item = Controls::SwipeItem;
        using Handler = swipe_collections::VectorChangedEventHandler<Item>;
        using Observable = swipe_collections::IObservableVector<Item>;

        SwipeItems();
        swipe_collections::IIterator<Item> First();
        swipe_collections::IVectorView<Item> GetView();
        uint32_t Size();
        Item GetAt(uint32_t index);
        bool IndexOf(Item const& item, uint32_t& index);
        uint32_t GetMany(uint32_t index, array_view<Item> values);

        void SetAt(uint32_t index, Item const& item);
        void InsertAt(uint32_t index, Item const& item);
        void Append(Item const& item);
        void RemoveAt(uint32_t index);
        void RemoveAtEnd();
        void Clear();
        void ReplaceAll(array_view<Item const> values);

        event_token VectorChanged(Handler const& handler);
        void VectorChanged(event_token const& token) noexcept;

    private:
        mux::runtime::tracker_ref<swipe_collections::IVector<Item>> items{ tracking };
        mux::runtime::CollectionEvent<Handler> events{ tracking };

        static void validate(SwipeMode mode, uint32_t count);

        void replacing(Property const& key, Object const& old, Object const& next) override;

        void notify();
    };
}
