// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TreeViewSelectionChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TreeViewSelectionChangedEventArgs : mux::runtime::Tracked<TreeViewSelectionChangedEventArgs,
        TreeViewSelectionChangedEventArgsT<TreeViewSelectionChangedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Vector = winrt::Windows::Foundation::Collections::IVector<IInspectable>;
        TreeViewSelectionChangedEventArgs(Vector const& additions, Vector const& removals)
        {
            added.set(additions);
            removed.set(removals);
        }
        Vector AddedItems() { return added.get(); }
        Vector RemovedItems() { return removed.get(); }
    private:
        mux::runtime::tracker_ref<Vector> added{ tracking }, removed{ tracking };
    };
}
