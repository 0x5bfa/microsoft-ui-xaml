// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NavigationViewItemCollapsedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NavigationViewItemCollapsedEventArgs :
        mux::runtime::Tracked<NavigationViewItemCollapsedEventArgs,
            NavigationViewItemCollapsedEventArgsT<NavigationViewItemCollapsedEventArgs,
                ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        NavigationViewItemCollapsedEventArgs(Controls::NavigationView const& view, Controls::NavigationViewItemBase const& value)
        {
            owner.set(view);
            container.set(value);
        }

        Controls::NavigationViewItemBase CollapsedItemContainer() { return container.get(); }
        IInspectable CollapsedItem()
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
