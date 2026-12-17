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
        winrt::Windows::Foundation::Collections::IVectorView<Element> GetView();
        winrt::Windows::Foundation::Collections::IIterator<Element> First();
        uint32_t Size();
        Element GetAt(uint32_t index);
        bool IndexOf(Element const& item, uint32_t& index);
        uint32_t GetMany(uint32_t start, array_view<Element> values);
        void SetAt(uint32_t index, Element const& item);
        void InsertAt(uint32_t index, Element const& item);
        void RemoveAt(uint32_t index);
        void Append(Element const& item);
        void RemoveAtEnd();
        void Clear();
        void ReplaceAll(array_view<Element const> values);
        void add_caster(Element const&);
        void remove_caster(Element const&) noexcept;
    private:
        weak_ref<Element> reference(Element const& item) const;
        List items;
        List casters;
    };
}
