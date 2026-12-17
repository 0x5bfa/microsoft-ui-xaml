// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.SelectionChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    SelectionChangedEventArgs::SelectionChangedEventArgs(List const& removedItems, List const& addedItems)
    {
            if (!removedItems || !addedItems) throw hresult_invalid_argument();
            removed.set(removedItems);
            added.set(addedItems);
        }

    SelectionChangedEventArgs::List SelectionChangedEventArgs::RemovedItems() { return removed.get(); }

    SelectionChangedEventArgs::List SelectionChangedEventArgs::AddedItems() { return added.get(); }

    Controls::SelectionChangedEventArgs SelectionChangedEventArgs::create(IInspectable const& sender, IInspectable const& old, IInspectable const& value)
    {
            auto from = make<mux::runtime::ObjectVector<IInspectable>>();
            auto to = make<mux::runtime::ObjectVector<IInspectable>>();
            if (old) from.Append(old);
            if (value) to.Append(value);
            auto args = make_self<SelectionChangedEventArgs>(from, to);
            args->original.set(sender);
            return args.as<Controls::SelectionChangedEventArgs>();
        }
}
