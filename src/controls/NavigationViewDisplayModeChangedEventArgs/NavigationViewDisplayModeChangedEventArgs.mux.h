// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NavigationViewDisplayModeChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NavigationViewDisplayModeChangedEventArgs : NavigationViewDisplayModeChangedEventArgsT<NavigationViewDisplayModeChangedEventArgs>
    {
        explicit NavigationViewDisplayModeChangedEventArgs(NavigationViewDisplayMode mode) : m_mode(mode) {}
        NavigationViewDisplayMode DisplayMode() const noexcept { return m_mode; }
        NavigationViewDisplayMode const m_mode;
    };
}
