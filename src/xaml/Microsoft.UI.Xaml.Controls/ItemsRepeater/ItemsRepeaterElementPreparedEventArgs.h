// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsRepeaterElementPreparedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsRepeaterElementPreparedEventArgs : mux::runtime::Tracked<ItemsRepeaterElementPreparedEventArgs, ItemsRepeaterElementPreparedEventArgsT<ItemsRepeaterElementPreparedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        ItemsRepeaterElementPreparedEventArgs(Xaml::UIElement const& element, int32_t valueIndex);
        Xaml::UIElement Element();
        int32_t Index();
    private:
        mux::runtime::tracker_ref<Xaml::UIElement> visual{ tracking };
        int32_t m_Index;
    };
}
