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
        NavigationViewItemExpandingEventArgs(Controls::NavigationView const& view, Controls::NavigationViewItemBase const& value)
        {
            owner.set(view);
            container.set(value);
        }

        Controls::NavigationViewItemBase ExpandingItemContainer() { return container.get(); }
        IInspectable ExpandingItem()
        {
            if (auto value = item.get()) return value;
            if (auto view = owner.get()) item.set(view.MenuItemFromContainer(container.get()));
            return item.get();
        }

    private:
        mux::runtime::tracker_ref<Controls::NavigationView> owner{ tracking };
        mux::runtime::tracker_ref<Controls::NavigationViewItemBase> container{ tracking };
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
    };
}
