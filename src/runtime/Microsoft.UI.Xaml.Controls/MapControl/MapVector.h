// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace map_vectors = winrt::Windows::Foundation::Collections;

    // Layers and elements may outlive their map and may be reinserted. The
    // collection owns the items, while the map observes the live membership.
    template<class T> struct MapVector;
    template<class T> using MapVectorBase = mux::runtime::TrackedVector<MapVector<T>, T,
        winrt::implements<MapVector<T>, map_vectors::IVector<T>, map_vectors::IIterable<T>,
            map_vectors::IObservableVector<T>, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>;

    template<class T> struct MapVector : MapVectorBase<T>
    {
        using Base = MapVectorBase<T>;
        using Handler = map_vectors::VectorChangedEventHandler<T>;
        using Change = map_vectors::CollectionChange;
        event_token VectorChanged(Handler const& handler) { return events.add(handler); }
        void VectorChanged(event_token const& token) noexcept { events.remove(token); }
        void SetAt(uint32_t index, T const& item)
        {
            Base::SetAt(index, item);
            notify(Change::ItemChanged, index);
        }
        void InsertAt(uint32_t index, T const& item)
        {
            Base::InsertAt(index, item);
            notify(Change::ItemInserted, index);
        }
        void Append(T const& item) { InsertAt(this->Size(), item); }
        void RemoveAt(uint32_t index)
        {
            Base::RemoveAt(index);
            notify(Change::ItemRemoved, index);
        }
        void RemoveAtEnd() { RemoveAt(this->Size() - 1); }
        void Clear() { Base::Clear(); notify(Change::Reset, 0); }
        void ReplaceAll(array_view<T const> values) { Base::ReplaceAll(values); notify(Change::Reset, 0); }

    private:
        mux::runtime::CollectionEvent<Handler> events{ this->tracking };
        void notify(Change change, uint32_t index)
        {
            events.notify(this->get_strong().template as<map_vectors::IObservableVector<T>>(),
                make<mux::runtime::VectorChangeArgs>(change, index));
        }
    };
}
