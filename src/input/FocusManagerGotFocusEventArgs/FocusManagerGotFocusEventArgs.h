// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.FocusManagerGotFocusEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct FocusManagerGotFocusEventArgs : mux::runtime::Tracked<FocusManagerGotFocusEventArgs, FocusManagerGotFocusEventArgsT<FocusManagerGotFocusEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        FocusManagerGotFocusEventArgs(Xaml::DependencyObject const& value, guid id);
        Xaml::DependencyObject NewFocusedElement();
        guid CorrelationId();
        guid correlation;
        mux::runtime::tracker_ref<Xaml::DependencyObject> element{ tracking };
    };
}
