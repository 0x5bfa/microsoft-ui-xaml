// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.SectionsInViewChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    SectionsInViewChangedEventArgs::SectionsInViewChangedEventArgs(Sections const& added, Sections const& removed)
    {
            m_added.set(added);
            m_removed.set(removed);
        }

    SectionsInViewChangedEventArgs::Sections SectionsInViewChangedEventArgs::AddedSections() { return m_added.get(); }

    SectionsInViewChangedEventArgs::Sections SectionsInViewChangedEventArgs::RemovedSections() { return m_removed.get(); }
}
