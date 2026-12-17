// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsSourceView.g.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>
#include "xaml/Microsoft.UI.Xaml/Collections/CollectionEvent.h"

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
        int32_t Count();
        IInspectable GetAt(int32_t index);
        bool HasKeyIndexMapping();
        hstring KeyFromIndex(int32_t index);
        int32_t IndexFromKey(hstring const& key);
        int32_t IndexOf(IInspectable const& item);
        event_token CollectionChanged(Handler const& handler);
        void CollectionChanged(event_token const& token) noexcept;
    private:
        void update(Change const&, Interop::NotifyCollectionChangedEventArgs const&);
        mux::runtime::tracker_ref<IInspectable> source{ tracking };
        mux::runtime::tracker_ref<Data> values{ tracking };
        mux::runtime::CollectionEvent<Handler> changed{ tracking };
        event_token vectorToken{}, bindableToken{}, collectionToken{};
    };
}
