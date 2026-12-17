// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "UIElementWeakCollection.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct UIElementWeakCollection : mux::runtime::Tracked<UIElementWeakCollection, UIElementWeakCollectionT<UIElementWeakCollection, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Element = Xaml::UIElement;
        using List = std::vector<weak_ref<Element>>;
        auto GetView()
        {
            std::vector<Element> snapshot;
            snapshot.reserve(Size());
            for (auto const& item : items) snapshot.push_back(item.get());
            return single_threaded_vector<Element>(std::move(snapshot)).GetView();
        }
        auto First() { return GetView().First(); }
        uint32_t Size() { tracking.check_thread(); return uint32_t(items.size()); }
        Element GetAt(uint32_t index)
        {
            if (index >= Size()) throw hresult_out_of_bounds();
            return items[index].get();
        }
        bool IndexOf(Element const& item, uint32_t& index) { return GetView().IndexOf(item, index); }
        uint32_t GetMany(uint32_t start, array_view<Element> values) { return GetView().GetMany(start, values); }
        void SetAt(uint32_t index, Element const& item)
        {
            if (index >= Size()) throw hresult_out_of_bounds();
            items[index] = reference(item);
        }
        void InsertAt(uint32_t index, Element const& item)
        {
            if (index > Size()) throw hresult_out_of_bounds();
            items.insert(items.begin() + index, reference(item));
        }
        void RemoveAt(uint32_t index)
        {
            if (index >= Size()) throw hresult_out_of_bounds();
            items.erase(items.begin() + index);
        }
        void Append(Element const& item) { InsertAt(Size(), item); }
        void RemoveAtEnd() { RemoveAt(Size() - 1); }
        void Clear() { tracking.check_thread(); items.clear(); }
        void ReplaceAll(array_view<Element const> values)
        {
            tracking.check_thread();
            List next;
            for (auto const& item : values) next.push_back(reference(item));
            items.swap(next);
        }
        void add_caster(Element const&);
        void remove_caster(Element const&) noexcept;
    private:
        weak_ref<Element> reference(Element const& item) const;
        List items;
        List casters;
    };
}
