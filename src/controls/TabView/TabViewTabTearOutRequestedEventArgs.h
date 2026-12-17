// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TabViewTabTearOutRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TabViewTabTearOutRequestedEventArgs : mux::runtime::Tracked<TabViewTabTearOutRequestedEventArgs,
        TabViewTabTearOutRequestedEventArgsT<TabViewTabTearOutRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TabViewTabTearOutRequestedEventArgs(IInspectable const& value, Xaml::UIElement const& container, UI::WindowId id);
        // Managed callers take ownership of each returned array.
        com_array<IInspectable> Items();
        com_array<Xaml::UIElement> Tabs();
        UI::WindowId NewWindowId() const;
    private:
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> tab{ tracking };
        UI::WindowId window{};
    };
}
