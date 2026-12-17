// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ElementFactoryRecycleArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ElementFactoryRecycleArgs : mux::runtime::Tracked<ElementFactoryRecycleArgs, ElementFactoryRecycleArgsT<ElementFactoryRecycleArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        Xaml::UIElement Element();
        void Element(Xaml::UIElement const& value);
        Xaml::UIElement Parent();
        void Parent(Xaml::UIElement const& value);
    private:
        mux::runtime::tracker_ref<Xaml::UIElement> element{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> parent{ tracking };
    };
}
