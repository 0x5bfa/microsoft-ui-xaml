// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsRepeaterElementClearingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsRepeaterElementClearingEventArgs : mux::runtime::Tracked<ItemsRepeaterElementClearingEventArgs, ItemsRepeaterElementClearingEventArgsT<ItemsRepeaterElementClearingEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        ItemsRepeaterElementClearingEventArgs(Xaml::UIElement const& element)
        {
            visual.set(element);
        }
        Xaml::UIElement Element() { return visual.get(); }
    private:
        mux::runtime::tracker_ref<Xaml::UIElement> visual{ tracking };
    };
}
