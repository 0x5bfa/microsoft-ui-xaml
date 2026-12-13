// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.FocusManagerLostFocusEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct FocusManagerLostFocusEventArgs : mux::runtime::Tracked<FocusManagerLostFocusEventArgs, FocusManagerLostFocusEventArgsT<FocusManagerLostFocusEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        FocusManagerLostFocusEventArgs(Xaml::DependencyObject const& value, guid id) : correlation(id) { element.set(value); }
        Xaml::DependencyObject OldFocusedElement() { return element.get(); }
        guid CorrelationId() { return correlation; }
        guid correlation;
        mux::runtime::tracker_ref<Xaml::DependencyObject> element{ tracking };
    };
}
