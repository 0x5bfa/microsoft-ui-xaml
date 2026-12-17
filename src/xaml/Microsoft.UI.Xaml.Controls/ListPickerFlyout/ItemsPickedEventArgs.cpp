// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.ItemsPickedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    ItemsPickedEventArgs::List ItemsPickedEventArgs::AddedItems() { return items(added); }

    ItemsPickedEventArgs::List ItemsPickedEventArgs::RemovedItems() { return items(removed); }

    ItemsPickedEventArgs::List ItemsPickedEventArgs::items(mux::runtime::tracker_ref<List>& slot)
    {
            if (!slot.get()) slot.set(make<mux::runtime::ObjectVector<Object>>());
            return slot.get();
        }
}
