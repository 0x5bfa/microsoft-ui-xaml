// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.BreadcrumbBarItemClickedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct BreadcrumbBarItemClickedEventArgs : mux::runtime::Tracked<BreadcrumbBarItemClickedEventArgs,
        BreadcrumbBarItemClickedEventArgsT<BreadcrumbBarItemClickedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        BreadcrumbBarItemClickedEventArgs(IInspectable const& item, int32_t index) : m_index(index) { m_item.set(item); }
        IInspectable Item() const { return m_item.get(); }
        int32_t Index() const noexcept { return m_index; }

    private:
        mux::runtime::tracker_ref<IInspectable> m_item{ tracking };
        int32_t const m_index;
    };
}
