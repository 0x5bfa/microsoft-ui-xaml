// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "DependencyObjectCollection.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    DependencyObjectCollection::DependencyObjectCollection() { items.set(make<::mux::runtime::ObjectVector<Child>>()); }

    uint32_t DependencyObjectCollection::Size() { return items.get().Size(); }

    DependencyObjectCollection::Child DependencyObjectCollection::GetAt(uint32_t index) { return items.get().GetAt(index); }

    uint32_t DependencyObjectCollection::GetMany(uint32_t index, array_view<Child> values) { return items.get().GetMany(index, values); }

    bool DependencyObjectCollection::IndexOf(Child const& item, uint32_t& index) { return items.get().IndexOf(item, index); }

    void DependencyObjectCollection::SetAt(uint32_t index, Child const& item)
    {
            items.get().SetAt(index, item);
            notify(Change::ItemChanged, index);
        }

    void DependencyObjectCollection::InsertAt(uint32_t index, Child const& item)
    {
            items.get().InsertAt(index, item);
            notify(Change::ItemInserted, index);
        }

    void DependencyObjectCollection::Append(Child const& item) { InsertAt(Size(), item); }

    void DependencyObjectCollection::RemoveAt(uint32_t index)
    {
            items.get().RemoveAt(index);
            notify(Change::ItemRemoved, index);
        }

    void DependencyObjectCollection::RemoveAtEnd() { RemoveAt(Size() - 1); }

    void DependencyObjectCollection::Clear()
    {
            items.get().Clear();
            notify(Change::Reset, 0);
        }

    void DependencyObjectCollection::ReplaceAll(array_view<Child const> values)
    {
            items.get().ReplaceAll(values);
            notify(Change::Reset, 0);
        }

    event_token DependencyObjectCollection::VectorChanged(Handler const& handler) { return events.add(handler); }

    void DependencyObjectCollection::VectorChanged(event_token const& token) noexcept { events.remove(token); }

    void DependencyObjectCollection::notify(Change change, uint32_t index)
    {
            events.notify(get_strong().as<Observable>(), make<::mux::runtime::VectorChangeArgs>(change, index));
        }

    winrt::Windows::Foundation::Collections::IIterator<DependencyObjectCollection::Child> DependencyObjectCollection::First() { return items.get().First(); }

    winrt::Windows::Foundation::Collections::IVectorView<DependencyObjectCollection::Child> DependencyObjectCollection::GetView() { return items.get().GetView(); }
}
