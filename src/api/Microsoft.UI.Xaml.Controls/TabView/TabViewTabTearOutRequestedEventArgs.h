// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TabViewTabTearOutRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TabViewTabTearOutRequestedEventArgs : mux::runtime::Tracked<TabViewTabTearOutRequestedEventArgs,
        TabViewTabTearOutRequestedEventArgsT<TabViewTabTearOutRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TabViewTabTearOutRequestedEventArgs(IInspectable const& value, Xaml::UIElement const& container, UI::WindowId id) : window(id)
        {
            item.set(value);
            tab.set(container);
        }
        // Managed callers take ownership of each returned array.
        com_array<IInspectable> Items() { return { item.get() }; }
        com_array<Xaml::UIElement> Tabs() { return { tab.get() }; }
        UI::WindowId NewWindowId() const { return window; }
    private:
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> tab{ tracking };
        UI::WindowId window{};
    };
}
