// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.GroupStyleSelector.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct GroupStyleSelector : mux::runtime::Tracked<GroupStyleSelector, GroupStyleSelectorT<GroupStyleSelector, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        Controls::GroupStyle SelectGroupStyle(IInspectable const& group, uint32_t level)
        {
            return get_strong().as<Controls::IGroupStyleSelectorOverrides>().SelectGroupStyleCore(group, level);
        }
        Controls::GroupStyle SelectGroupStyleCore(IInspectable const&, uint32_t) { return nullptr; }
    };
}
