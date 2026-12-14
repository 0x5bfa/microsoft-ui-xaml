// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.ItemsRepeaterElementIndexChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ItemsRepeaterElementIndexChangedEventArgs : mux::runtime::Tracked<ItemsRepeaterElementIndexChangedEventArgs, ItemsRepeaterElementIndexChangedEventArgsT<ItemsRepeaterElementIndexChangedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        ItemsRepeaterElementIndexChangedEventArgs(Xaml::UIElement const& element, int32_t valueOldIndex, int32_t valueNewIndex)
        {
            visual.set(element);
            m_OldIndex = valueOldIndex;
            m_NewIndex = valueNewIndex;
        }
        Xaml::UIElement Element() { return visual.get(); }
        int32_t OldIndex() { return m_OldIndex; }
        int32_t NewIndex() { return m_NewIndex; }
    private:
        mux::runtime::tracker_ref<Xaml::UIElement> visual{ tracking };
        int32_t m_OldIndex;
        int32_t m_NewIndex;
    };
}
