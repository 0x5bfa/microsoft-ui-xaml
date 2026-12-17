// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.HubSectionHeaderClickEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    HubSectionHeaderClickEventArgs::HubSectionHeaderClickEventArgs(Controls::HubSection const& section) { m_section.set(section); }

    Controls::HubSection HubSectionHeaderClickEventArgs::Section() { return m_section.get(); }
}
