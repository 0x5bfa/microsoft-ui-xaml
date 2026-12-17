// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.TabViewExternalTornOutTabsDroppingEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct TabViewExternalTornOutTabsDroppingEventArgs : mux::runtime::Tracked<TabViewExternalTornOutTabsDroppingEventArgs,
        TabViewExternalTornOutTabsDroppingEventArgsT<TabViewExternalTornOutTabsDroppingEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        TabViewExternalTornOutTabsDroppingEventArgs(IInspectable const& value, Xaml::UIElement const& container, int32_t index);
        // Managed callers take ownership of each returned array.
        com_array<IInspectable> Items();
        com_array<Xaml::UIElement> Tabs();
        int32_t DropIndex() const;
        bool AllowDrop() const;
        void AllowDrop(bool value);
    private:
        mux::runtime::tracker_ref<IInspectable> item{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> tab{ tracking };
        int32_t position;
        bool allowed{};
    };
}
