// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Controls.NavigationViewDisplayModeChangedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    NavigationViewDisplayModeChangedEventArgs::NavigationViewDisplayModeChangedEventArgs(NavigationViewDisplayMode mode) : m_mode(mode) {}

    NavigationViewDisplayMode NavigationViewDisplayModeChangedEventArgs::DisplayMode() const noexcept { return m_mode; }
}
