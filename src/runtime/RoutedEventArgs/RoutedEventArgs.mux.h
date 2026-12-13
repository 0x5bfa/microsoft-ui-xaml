// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "RoutedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct RoutedEventArgs : mux::runtime::Tracked<RoutedEventArgs, RoutedEventArgsT<RoutedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        IInspectable OriginalSource() { return original.get(); }
        mux::runtime::tracker_ref<IInspectable> original{ tracking };
    };
}
