// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.HubSectionCollection.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    HubSectionCollection::Snapshot<hub_collections::IIterator> HubSectionCollection::First() { return { snapshot() }; }

    HubSectionCollection::Snapshot<hub_collections::IVectorView> HubSectionCollection::GetView() { return { snapshot() }; }

    bool HubSectionCollection::IndexOf(IInspectable const& value, uint32_t& index) { return IndexOf(value.as<Section>(), index); }

    void HubSectionCollection::Append(IInspectable const& value) { Append(value.as<Section>()); }

    void HubSectionCollection::InsertAt(uint32_t index, IInspectable const& value) { InsertAt(index, value.as<Section>()); }

    void HubSectionCollection::SetAt(uint32_t index, IInspectable const& value) { SetAt(index, value.as<Section>()); }

    uint32_t HubSectionCollection::GetMany(uint32_t index, array_view<IInspectable> result)
    {
            uint32_t n{};
            while (index < Size() && n < result.size()) result[n++] = GetAt(index++);
            return n;
        }

    void HubSectionCollection::ReplaceAll(array_view<IInspectable const> values)
    {
            List items;
            items.reserve(values.size());
            for (auto const& value : values) items.push_back(value.as<Section>());
            HubCollectionBase::ReplaceAll(items);
        }
}
