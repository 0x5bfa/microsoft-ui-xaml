// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "controls/ItemCollection/ItemCollection.mux.h"
#include "DependencyObjectCollection.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // InkToolbar.Children must expose both the observable vector ABI and
    // IDependencyObject. Use the runtime's tracked vector for the child references.
    struct InkToolbarChildren : Xaml::implementation::DependencyObjectCollectionT<
        InkToolbarChildren, Xaml::implementation::DependencyObject>
    {
        using Child = Xaml::DependencyObject;
        using Vector = winrt::Windows::Foundation::Collections::IVector<Child>;
        using Observable = winrt::Windows::Foundation::Collections::IObservableVector<Child>;
        using Handler = winrt::Windows::Foundation::Collections::VectorChangedEventHandler<Child>;
        using Change = winrt::Windows::Foundation::Collections::CollectionChange;

        InkToolbarChildren() { items.set(make<::mux::runtime::ObjectVector<Child>>()); }

        auto First() { return items.get().First(); }
        auto GetView() { return items.get().GetView(); }
        uint32_t Size() { return items.get().Size(); }
        Child GetAt(uint32_t index) { return items.get().GetAt(index); }
        uint32_t GetMany(uint32_t index, array_view<Child> values) { return items.get().GetMany(index, values); }
        bool IndexOf(Child const& item, uint32_t& index) { return items.get().IndexOf(item, index); }

        void SetAt(uint32_t index, Child const& item)
        {
            items.get().SetAt(index, item);
            notify(Change::ItemChanged, index);
        }
        void InsertAt(uint32_t index, Child const& item)
        {
            items.get().InsertAt(index, item);
            notify(Change::ItemInserted, index);
        }
        void Append(Child const& item) { InsertAt(Size(), item); }
        void RemoveAt(uint32_t index)
        {
            items.get().RemoveAt(index);
            notify(Change::ItemRemoved, index);
        }
        void RemoveAtEnd() { RemoveAt(Size() - 1); }
        void Clear()
        {
            items.get().Clear();
            notify(Change::Reset, 0);
        }
        void ReplaceAll(array_view<Child const> values)
        {
            items.get().ReplaceAll(values);
            notify(Change::Reset, 0);
        }

        event_token VectorChanged(Handler const& handler) { return events.add(handler); }
        void VectorChanged(event_token const& token) noexcept { events.remove(token); }

    private:
        ::mux::runtime::tracker_ref<Vector> items{ tracking };
        ::mux::runtime::CollectionEvent<Handler> events{ tracking };
        void notify(Change change, uint32_t index)
        {
            events.notify(get_strong().as<Observable>(), make<ItemCollection::ChangeArgs>(change, index));
        }
    };
}
