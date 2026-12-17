// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemCollection.g.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "xaml/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemCollection : mux::runtime::TrackedVector<ItemCollection, mux::runtime::Object,
        ItemCollectionT<ItemCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Handler = winrt::Windows::Foundation::Collections::VectorChangedEventHandler<IInspectable>;
        using Observable = winrt::Windows::Foundation::Collections::IObservableVector<IInspectable>;
        using Change = winrt::Windows::Foundation::Collections::CollectionChange;
        using Args = winrt::Windows::Foundation::Collections::IVectorChangedEventArgs;
        using Base = mux::runtime::TrackedVector<ItemCollection, mux::runtime::Object,
            ItemCollectionT<ItemCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>;
        using ChangeArgs = mux::runtime::VectorChangeArgs;

        event_token VectorChanged(Handler const& handler);
        void VectorChanged(event_token const& token) noexcept;
        void SetAt(uint32_t index, IInspectable const& item);
        void InsertAt(uint32_t index, IInspectable const& item);
        void Append(IInspectable const& item);
        void RemoveAt(uint32_t index);
        void RemoveAtEnd();
        void Clear();
        void ReplaceAll(array_view<IInspectable const> items);
        void synchronize(List const& values, bool fromSource, Args const& args = nullptr);

    private:
        bool bound{};
        mux::runtime::CollectionEvent<Handler> events{ tracking };
        void writable();
        void notify(Change change, uint32_t index);
    };
}
