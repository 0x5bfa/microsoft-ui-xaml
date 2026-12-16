// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TabViewTabDroppedOutsideEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TabViewTabDroppedOutsideEventArgs : mux::runtime::Tracked<TabViewTabDroppedOutsideEventArgs,
        TabViewTabDroppedOutsideEventArgsT<TabViewTabDroppedOutsideEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TabViewTabDroppedOutsideEventArgs(IInspectable const& value, Controls::TabViewItem const& container)
        {
            item.set(value);
            tab.set(container);
        }
        IInspectable Item() { return item.get(); }
        Controls::TabViewItem Tab() { return tab.get(); }
    private:
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        mux::runtime::tracker_ref<Controls::TabViewItem> tab{ tracking };
    };
}
