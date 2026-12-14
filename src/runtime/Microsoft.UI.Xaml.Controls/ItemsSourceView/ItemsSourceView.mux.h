// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsSourceView.g.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>
#include "runtime/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsSourceView : mux::runtime::Tracked<ItemsSourceView, ItemsSourceViewT<ItemsSourceView, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Handler = Interop::NotifyCollectionChangedEventHandler;
        using Observable = winrt::Windows::Foundation::Collections::IObservableVector<IInspectable>;
        using Change = winrt::Windows::Foundation::Collections::IVectorChangedEventArgs;
        using Data = winrt::Windows::Foundation::Collections::IVector<IInspectable>;
        explicit ItemsSourceView(IInspectable const&);
        ~ItemsSourceView();
        int32_t Count() { return int32_t(values.get().Size()); }
        IInspectable GetAt(int32_t index) { return values.get().GetAt(index); }
        bool HasKeyIndexMapping() { return !!source.get().try_as<Controls::IKeyIndexMapping>(); }
        hstring KeyFromIndex(int32_t index) { return source.get().as<Controls::IKeyIndexMapping>().KeyFromIndex(index); }
        int32_t IndexFromKey(hstring const& key) { return source.get().as<Controls::IKeyIndexMapping>().IndexFromKey(key); }
        int32_t IndexOf(IInspectable const& item);
        event_token CollectionChanged(Handler const& handler) { return changed.add(handler); }
        void CollectionChanged(event_token const& token) noexcept { changed.remove(token); }
    private:
        void update(Change const&, Interop::NotifyCollectionChangedEventArgs const&);
        mux::runtime::tracker_ref<IInspectable> source{ tracking };
        mux::runtime::tracker_ref<Data> values{ tracking };
        mux::runtime::CollectionEvent<Handler> changed{ tracking };
        event_token vectorToken{}, bindableToken{}, collectionToken{};
    };
}
