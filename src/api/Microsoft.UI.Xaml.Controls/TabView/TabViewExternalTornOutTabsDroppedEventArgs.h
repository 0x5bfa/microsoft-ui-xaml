// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TabViewExternalTornOutTabsDroppedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TabViewExternalTornOutTabsDroppedEventArgs : mux::runtime::Tracked<TabViewExternalTornOutTabsDroppedEventArgs,
        TabViewExternalTornOutTabsDroppedEventArgsT<TabViewExternalTornOutTabsDroppedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TabViewExternalTornOutTabsDroppedEventArgs(IInspectable const& value, Xaml::UIElement const& container, int32_t index) : position(index)
        {
            item.set(value);
            tab.set(container);
        }
        // Managed callers take ownership of each returned array.
        com_array<IInspectable> Items() { return { item.get() }; }
        com_array<Xaml::UIElement> Tabs() { return { tab.get() }; }
        int32_t DropIndex() const { return position; }
    private:
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> tab{ tracking };
        int32_t position;
    };
}
