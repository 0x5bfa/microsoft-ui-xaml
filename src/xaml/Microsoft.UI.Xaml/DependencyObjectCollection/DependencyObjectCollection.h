// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/Collections/CollectionEvent.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"
#include "DependencyObjectCollection.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct DependencyObjectCollection : DependencyObjectCollectionT<DependencyObjectCollection, DependencyObject>
    {
        using Child = Xaml::DependencyObject;
        using Vector = winrt::Windows::Foundation::Collections::IVector<Child>;
        using Observable = winrt::Windows::Foundation::Collections::IObservableVector<Child>;
        using Handler = winrt::Windows::Foundation::Collections::VectorChangedEventHandler<Child>;
        using Change = winrt::Windows::Foundation::Collections::CollectionChange;

        DependencyObjectCollection();

        winrt::Windows::Foundation::Collections::IIterator<Child> First();
        winrt::Windows::Foundation::Collections::IVectorView<Child> GetView();
        uint32_t Size();
        Child GetAt(uint32_t index);
        uint32_t GetMany(uint32_t index, array_view<Child> values);
        bool IndexOf(Child const& item, uint32_t& index);

        void SetAt(uint32_t index, Child const& item);
        void InsertAt(uint32_t index, Child const& item);
        void Append(Child const& item);
        void RemoveAt(uint32_t index);
        void RemoveAtEnd();
        void Clear();
        void ReplaceAll(array_view<Child const> values);

        event_token VectorChanged(Handler const& handler);
        void VectorChanged(event_token const& token) noexcept;

    private:
        ::mux::runtime::tracker_ref<Vector> items{ tracking };
        ::mux::runtime::CollectionEvent<Handler> events{ tracking };
        void notify(Change change, uint32_t index);
    };
}
