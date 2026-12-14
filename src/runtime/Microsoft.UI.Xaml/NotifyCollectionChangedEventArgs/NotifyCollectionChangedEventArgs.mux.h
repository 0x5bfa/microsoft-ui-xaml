// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Interop.NotifyCollectionChangedEventArgs.g.h"
#include <winrt/Microsoft.UI.Xaml.Interop.h>

namespace winrt::Microsoft::UI::Xaml::Interop::implementation
{
    struct NotifyCollectionChangedEventArgs : mux::runtime::Tracked<NotifyCollectionChangedEventArgs, NotifyCollectionChangedEventArgsT<NotifyCollectionChangedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using List = Interop::IBindableVector;
        NotifyCollectionChangedEventArgs(Interop::NotifyCollectionChangedAction action, List const& added, List const& removed,
            int32_t newIndex, int32_t oldIndex) : action(action), current(newIndex), previous(oldIndex)
        {
            next.set(added);
            old.set(removed);
        }
        Interop::NotifyCollectionChangedAction Action() { return action; }
        List NewItems() { return next.get(); }
        List OldItems() { return old.get(); }
        int32_t NewStartingIndex() { return current; }
        int32_t OldStartingIndex() { return previous; }
    private:
        Interop::NotifyCollectionChangedAction action;
        int32_t current, previous;
        mux::runtime::tracker_ref<List> next{ tracking }, old{ tracking };
    };
}
