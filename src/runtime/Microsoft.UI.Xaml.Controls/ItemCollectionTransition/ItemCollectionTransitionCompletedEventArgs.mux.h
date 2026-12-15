// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml.Controls/ItemCollectionTransition/ItemCollectionTransition.mux.h"
#include "Controls.ItemCollectionTransitionCompletedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemCollectionTransitionCompletedEventArgs : mux::runtime::Tracked<ItemCollectionTransitionCompletedEventArgs,
        ItemCollectionTransitionCompletedEventArgsT<ItemCollectionTransitionCompletedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit ItemCollectionTransitionCompletedEventArgs(Controls::ItemCollectionTransition const& value)
        {
            transition.set(value);
        }
        Controls::ItemCollectionTransition Transition() { return transition.get(); }
        Xaml::UIElement Element() { return get_self<ItemCollectionTransition>(Transition())->Element(); }
    private:
        mux::runtime::tracker_ref<Controls::ItemCollectionTransition> transition{ tracking };
    };
}
