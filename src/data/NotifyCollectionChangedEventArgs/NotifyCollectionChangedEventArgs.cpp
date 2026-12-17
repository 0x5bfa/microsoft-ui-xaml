// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Interop.NotifyCollectionChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Interop::implementation
{
    NotifyCollectionChangedEventArgs::NotifyCollectionChangedEventArgs(Interop::NotifyCollectionChangedAction action, List const& added, List const& removed,
            int32_t newIndex, int32_t oldIndex) : action(action), current(newIndex), previous(oldIndex)
        {
            next.set(added);
            old.set(removed);
        }

    Interop::NotifyCollectionChangedAction NotifyCollectionChangedEventArgs::Action() { return action; }

    NotifyCollectionChangedEventArgs::List NotifyCollectionChangedEventArgs::NewItems() { return next.get(); }

    NotifyCollectionChangedEventArgs::List NotifyCollectionChangedEventArgs::OldItems() { return old.get(); }

    int32_t NotifyCollectionChangedEventArgs::NewStartingIndex() { return current; }

    int32_t NotifyCollectionChangedEventArgs::OldStartingIndex() { return previous; }
}
