// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "ElementFactoryGetArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct ElementFactoryGetArgs : mux::runtime::Tracked<ElementFactoryGetArgs, ElementFactoryGetArgsT<ElementFactoryGetArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        IInspectable Data() { return data.get(); }
        void Data(IInspectable const& value) { data.set(value); }
        Xaml::UIElement Parent() { return parent.get(); }
        void Parent(Xaml::UIElement const& value) { parent.set(value); }
    private:
        mux::runtime::tracker_ref<IInspectable> data{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> parent{ tracking };
    };
}
