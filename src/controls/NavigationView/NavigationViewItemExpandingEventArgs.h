// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NavigationViewItemExpandingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NavigationViewItemExpandingEventArgs :
        mux::runtime::Tracked<NavigationViewItemExpandingEventArgs,
            NavigationViewItemExpandingEventArgsT<NavigationViewItemExpandingEventArgs,
                ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        NavigationViewItemExpandingEventArgs(Controls::NavigationView const& view, Controls::NavigationViewItemBase const& value);

        Controls::NavigationViewItemBase ExpandingItemContainer();
        IInspectable ExpandingItem();

    private:
        mux::runtime::tracker_ref<Controls::NavigationView> owner{ tracking };
        mux::runtime::tracker_ref<Controls::NavigationViewItemBase> container{ tracking };
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
    };
}
