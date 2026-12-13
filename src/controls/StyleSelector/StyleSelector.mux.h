// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.StyleSelector.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct StyleSelector : mux::runtime::Tracked<StyleSelector, StyleSelectorT<StyleSelector, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        Xaml::Style SelectStyle(IInspectable const& item, Xaml::DependencyObject const& container)
        {
            return get_strong().as<Controls::IStyleSelectorOverrides>().SelectStyleCore(item, container);
        }
        Xaml::Style SelectStyleCore(IInspectable const&, Xaml::DependencyObject const&) { return nullptr; }
    };
}
