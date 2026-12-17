// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NavigationViewItemInvokedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NavigationViewItemInvokedEventArgs : mux::runtime::Tracked<NavigationViewItemInvokedEventArgs, NavigationViewItemInvokedEventArgsT<NavigationViewItemInvokedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        IInspectable InvokedItem() { return item.get(); }
        Controls::NavigationViewItemBase InvokedItemContainer() { return container.get(); }
        bool IsSettingsInvoked() { return settings; }
        Media::Animation::NavigationTransitionInfo RecommendedNavigationTransitionInfo() { return transition.get(); }
        bool settings{};
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        mux::runtime::tracker_ref<Controls::NavigationViewItemBase> container{ tracking };
        mux::runtime::tracker_ref<Media::Animation::NavigationTransitionInfo> transition{ tracking };
    };
}
