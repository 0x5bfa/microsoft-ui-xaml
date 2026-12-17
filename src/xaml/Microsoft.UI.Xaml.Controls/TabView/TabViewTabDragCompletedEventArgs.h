// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TabViewTabDragCompletedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TabViewTabDragCompletedEventArgs : mux::runtime::Tracked<TabViewTabDragCompletedEventArgs,
        TabViewTabDragCompletedEventArgsT<TabViewTabDragCompletedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TabViewTabDragCompletedEventArgs(Controls::DragItemsCompletedEventArgs const& source,
            IInspectable const& value, Controls::TabViewItem const& container)
        {
            args.set(source);
            item.set(value);
            tab.set(container);
        }
        IInspectable Item() { return item.get(); }
        Controls::TabViewItem Tab() { return tab.get(); }
        auto DropResult() { return args.get().DropResult(); }
    private:
        mux::runtime::tracker_ref<Controls::DragItemsCompletedEventArgs> args{ tracking };
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        mux::runtime::tracker_ref<Controls::TabViewItem> tab{ tracking };
    };
}
