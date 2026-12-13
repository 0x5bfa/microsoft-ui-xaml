// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemCollection.g.h"
#include "runtime/Collections/TrackedVector.h"
#include "runtime/Collections/CollectionEvent.h"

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
        struct ChangeArgs : winrt::implements<ChangeArgs, Args>
        {
            ChangeArgs(Change action, uint32_t index) : action(action), index(index) {}
            Change CollectionChange() { return action; }
            uint32_t Index() { return index; }
            Change action;
            uint32_t index;
        };

        event_token VectorChanged(Handler const& handler) { return events.add(handler); }
        void VectorChanged(event_token const& token) noexcept { events.remove(token); }
        void SetAt(uint32_t index, IInspectable const& item)
        {
            writable();
            Base::SetAt(index, item);
            notify(Change::ItemChanged, index);
        }
        void InsertAt(uint32_t index, IInspectable const& item)
        {
            writable();
            Base::InsertAt(index, item);
            notify(Change::ItemInserted, index);
        }
        void Append(IInspectable const& item) { InsertAt(Size(), item); }
        void RemoveAt(uint32_t index)
        {
            writable();
            Base::RemoveAt(index);
            notify(Change::ItemRemoved, index);
        }
        void RemoveAtEnd() { RemoveAt(Size() - 1); }
        void Clear()
        {
            writable();
            Base::Clear();
            notify(Change::Reset, 0);
        }
        void ReplaceAll(array_view<IInspectable const> items)
        {
            writable();
            Base::ReplaceAll(items);
            notify(Change::Reset, 0);
        }
        void synchronize(List const& values, bool fromSource, Args const& args = nullptr)
        {
            Base::ReplaceAll(values);
            bound = fromSource;
            if (args) notify(args.CollectionChange(), args.Index());
            else notify(Change::Reset, 0);
        }

    private:
        bool bound{};
        mux::runtime::CollectionEvent<Handler> events{ tracking };
        void writable()
        {
            tracking.check_thread();
            if (bound) throw hresult_illegal_method_call(L"ItemsSource owns the item collection.");
        }
        void notify(Change change, uint32_t index)
        {
            auto sender = get_strong().as<Observable>();
            events.notify(sender, make<ChangeArgs>(change, index));
        }
    };
}
