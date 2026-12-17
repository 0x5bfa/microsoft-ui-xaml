// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TabViewTabTearOutWindowRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TabViewTabTearOutWindowRequestedEventArgs : mux::runtime::Tracked<TabViewTabTearOutWindowRequestedEventArgs,
        TabViewTabTearOutWindowRequestedEventArgsT<TabViewTabTearOutWindowRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TabViewTabTearOutWindowRequestedEventArgs(IInspectable const& value, Xaml::UIElement const& container)
        {
            item.set(value);
            tab.set(container);
        }
        // Managed callers take ownership of each returned array.
        com_array<IInspectable> Items() { return { item.get() }; }
        com_array<Xaml::UIElement> Tabs() { return { tab.get() }; }
        UI::WindowId NewWindowId() const { return window; }
        void NewWindowId(UI::WindowId const& value) { window = value; }
    private:
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> tab{ tracking };
        UI::WindowId window{};
    };
}
