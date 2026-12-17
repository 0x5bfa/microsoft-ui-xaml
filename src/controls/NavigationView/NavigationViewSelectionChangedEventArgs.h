// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NavigationViewSelectionChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NavigationViewSelectionChangedEventArgs : mux::runtime::Tracked<NavigationViewSelectionChangedEventArgs, NavigationViewSelectionChangedEventArgsT<NavigationViewSelectionChangedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        IInspectable SelectedItem();
        Controls::NavigationViewItemBase SelectedItemContainer();
        bool IsSettingsSelected();
        Media::Animation::NavigationTransitionInfo RecommendedNavigationTransitionInfo();
        bool settings{};
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        mux::runtime::tracker_ref<Controls::NavigationViewItemBase> container{ tracking };
        mux::runtime::tracker_ref<Media::Animation::NavigationTransitionInfo> transition{ tracking };
    };
}
