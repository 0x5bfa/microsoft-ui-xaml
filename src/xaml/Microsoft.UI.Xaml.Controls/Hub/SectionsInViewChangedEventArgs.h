// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.SectionsInViewChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct SectionsInViewChangedEventArgs : mux::runtime::Tracked<SectionsInViewChangedEventArgs,
        SectionsInViewChangedEventArgsT<SectionsInViewChangedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Sections = winrt::Windows::Foundation::Collections::IVector<Controls::HubSection>;
        SectionsInViewChangedEventArgs(Sections const& added, Sections const& removed)
        {
            m_added.set(added);
            m_removed.set(removed);
        }
        Sections AddedSections() { return m_added.get(); }
        Sections RemovedSections() { return m_removed.get(); }

    private:
        mux::runtime::tracker_ref<Sections> m_added{ tracking }, m_removed{ tracking };
    };
}
