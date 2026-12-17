// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.SwipeItems.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    SwipeItems::SwipeItems() { items.set(make<mux::runtime::ObjectVector<Item>>()); }

    uint32_t SwipeItems::Size() { return items.get().Size(); }

    SwipeItems::Item SwipeItems::GetAt(uint32_t index) { return items.get().GetAt(index); }

    bool SwipeItems::IndexOf(Item const& item, uint32_t& index) { return items.get().IndexOf(item, index); }

    uint32_t SwipeItems::GetMany(uint32_t index, array_view<Item> values) { return items.get().GetMany(index, values); }

    void SwipeItems::SetAt(uint32_t index, Item const& item)
    {
            items.get().SetAt(index, item);
            notify();
        }

    void SwipeItems::InsertAt(uint32_t index, Item const& item)
    {
            validate(Mode(), Size() + 1);
            items.get().InsertAt(index, item);
            notify();
        }

    void SwipeItems::Append(Item const& item) { InsertAt(Size(), item); }

    void SwipeItems::RemoveAt(uint32_t index)
    {
            items.get().RemoveAt(index);
            notify();
        }

    void SwipeItems::RemoveAtEnd() { RemoveAt(Size() - 1); }

    void SwipeItems::Clear()
    {
            items.get().Clear();
            notify();
        }

    void SwipeItems::ReplaceAll(array_view<Item const> values)
    {
            validate(Mode(), values.size());
            items.get().ReplaceAll(values);
            notify();
        }

    event_token SwipeItems::VectorChanged(Handler const& handler) { return events.add(handler); }

    void SwipeItems::VectorChanged(event_token const& token) noexcept { events.remove(token); }

    void SwipeItems::validate(SwipeMode mode, uint32_t count)
    {
            if (mode == SwipeMode::Execute && count > 1)
                throw hresult_invalid_argument(L"Execute items should only have one item.");
        }

    void SwipeItems::replacing(Property const& key, Object const& old, Object const& next)
    {
            DependencyObject::replacing(key, old, next);
            if (&key == &ModeDescriptor) validate(unbox_value<SwipeMode>(next), Size());
        }

    void SwipeItems::notify()
    {
            // SwipeItems historically sends a null argument for all edits.
            events.notify(get_strong().as<Observable>(), swipe_collections::IVectorChangedEventArgs{ nullptr });
        }

    swipe_collections::IIterator<SwipeItems::Item> SwipeItems::First() { return items.get().First(); }

    swipe_collections::IVectorView<SwipeItems::Item> SwipeItems::GetView() { return items.get().GetView(); }
}
