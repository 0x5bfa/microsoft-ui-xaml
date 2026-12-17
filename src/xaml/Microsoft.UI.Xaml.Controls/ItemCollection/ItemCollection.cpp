// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ItemCollection.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    event_token ItemCollection::VectorChanged(Handler const& handler) { return events.add(handler); }

    void ItemCollection::VectorChanged(event_token const& token) noexcept { events.remove(token); }

    void ItemCollection::SetAt(uint32_t index, IInspectable const& item)
    {
            writable();
            Base::SetAt(index, item);
            notify(Change::ItemChanged, index);
        }

    void ItemCollection::InsertAt(uint32_t index, IInspectable const& item)
    {
            writable();
            Base::InsertAt(index, item);
            notify(Change::ItemInserted, index);
        }

    void ItemCollection::Append(IInspectable const& item) { InsertAt(Size(), item); }

    void ItemCollection::RemoveAt(uint32_t index)
    {
            writable();
            Base::RemoveAt(index);
            notify(Change::ItemRemoved, index);
        }

    void ItemCollection::RemoveAtEnd() { RemoveAt(Size() - 1); }

    void ItemCollection::Clear()
    {
            writable();
            Base::Clear();
            notify(Change::Reset, 0);
        }

    void ItemCollection::ReplaceAll(array_view<IInspectable const> items)
    {
            writable();
            Base::ReplaceAll(items);
            notify(Change::Reset, 0);
        }

    void ItemCollection::synchronize(List const& values, bool fromSource, Args const& args )
    {
            Base::ReplaceAll(values);
            bound = fromSource;
            if (args) notify(args.CollectionChange(), args.Index());
            else notify(Change::Reset, 0);
        }

    void ItemCollection::writable()
    {
            tracking.check_thread();
            if (bound) throw hresult_illegal_method_call(L"ItemsSource owns the item collection.");
        }

    void ItemCollection::notify(Change change, uint32_t index)
    {
            auto sender = get_strong().as<Observable>();
            events.notify(sender, make<ChangeArgs>(change, index));
        }
}
