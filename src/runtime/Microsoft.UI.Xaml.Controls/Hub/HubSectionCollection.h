// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.HubSectionCollection.g.h"
#include "runtime/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace hub_collections = winrt::Windows::Foundation::Collections;

    struct HubSectionCollection;
    using HubCollectionBase = mux::runtime::TrackedVector<HubSectionCollection, Controls::HubSection,
        HubSectionCollectionT<HubSectionCollection, hub_collections::IVector<mux::runtime::Object>,
            hub_collections::IIterable<mux::runtime::Object>, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>;

    // XAML also inserts sections through the object vector. Both interfaces
    // must validate, parent and publish exactly the same edits.
    struct HubSectionCollection : HubCollectionBase
    {
        using Section = Controls::HubSection;
        using HubCollectionBase::IndexOf;
        using HubCollectionBase::GetMany;
        using HubCollectionBase::ReplaceAll;
        using HubCollectionBase::Append;
        using HubCollectionBase::InsertAt;
        using HubCollectionBase::SetAt;

        template<template<class> class Interface>
        struct Snapshot
        {
            List values;
            operator Interface<Section>()
            {
                auto result = single_threaded_vector<Section>(std::move(values));
                if constexpr (std::is_same_v<Interface<Section>, hub_collections::IIterator<Section>>) return result.First();
                else return result.GetView();
            }
            operator Interface<IInspectable>()
            {
                auto result = single_threaded_vector<IInspectable>(std::vector<IInspectable>(values.begin(), values.end()));
                if constexpr (std::is_same_v<Interface<IInspectable>, hub_collections::IIterator<IInspectable>>) return result.First();
                else return result.GetView();
            }
        };

        Snapshot<hub_collections::IIterator> First() { return { snapshot() }; }
        Snapshot<hub_collections::IVectorView> GetView() { return { snapshot() }; }
        bool IndexOf(IInspectable const& value, uint32_t& index) { return IndexOf(value.as<Section>(), index); }
        void Append(IInspectable const& value) { Append(value.as<Section>()); }
        void InsertAt(uint32_t index, IInspectable const& value) { InsertAt(index, value.as<Section>()); }
        void SetAt(uint32_t index, IInspectable const& value) { SetAt(index, value.as<Section>()); }
        uint32_t GetMany(uint32_t index, array_view<IInspectable> result)
        {
            uint32_t n{};
            while (index < Size() && n < result.size()) result[n++] = GetAt(index++);
            return n;
        }
        void ReplaceAll(array_view<IInspectable const> values)
        {
            List items;
            items.reserve(values.size());
            for (auto const& value : values) items.push_back(value.as<Section>());
            HubCollectionBase::ReplaceAll(items);
        }
    };
}
