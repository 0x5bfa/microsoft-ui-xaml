// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.HubSectionHeaderClickEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct HubSectionHeaderClickEventArgs : mux::runtime::Tracked<HubSectionHeaderClickEventArgs,
        HubSectionHeaderClickEventArgsT<HubSectionHeaderClickEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        HubSectionHeaderClickEventArgs() = default;
        explicit HubSectionHeaderClickEventArgs(Controls::HubSection const& section) { m_section.set(section); }
        Controls::HubSection Section() { return m_section.get(); }

    private:
        mux::runtime::tracker_ref<Controls::HubSection> m_section{ tracking };
    };
}
