// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.NavigationViewDisplayModeChangedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct NavigationViewDisplayModeChangedEventArgs : NavigationViewDisplayModeChangedEventArgsT<NavigationViewDisplayModeChangedEventArgs>
    {
        explicit NavigationViewDisplayModeChangedEventArgs(NavigationViewDisplayMode mode);
        NavigationViewDisplayMode DisplayMode() const noexcept;
        NavigationViewDisplayMode const m_mode;
    };
}
