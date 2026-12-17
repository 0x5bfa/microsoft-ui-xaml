// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.FocusedElementRemovedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct FocusedElementRemovedEventArgs : mux::runtime::Tracked<FocusedElementRemovedEventArgs,
        FocusedElementRemovedEventArgsT<FocusedElementRemovedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Target = Xaml::DependencyObject;
        FocusedElementRemovedEventArgs(Target const& old, Target const& proposed);

        Target OldFocusedElement();
        Target NewFocusedElement();
        void NewFocusedElement(Target const& value);

    private:
        mux::runtime::tracker_ref<Target> previous{ tracking }, next{ tracking };
    };
}
