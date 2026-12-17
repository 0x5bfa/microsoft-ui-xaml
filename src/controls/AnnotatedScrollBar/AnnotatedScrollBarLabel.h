// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AnnotatedScrollBarLabel.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AnnotatedScrollBarLabel : mux::runtime::Tracked<AnnotatedScrollBarLabel,
        AnnotatedScrollBarLabelT<AnnotatedScrollBarLabel, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        AnnotatedScrollBarLabel(IInspectable const& value, double offset);
        IInspectable Content();
        double ScrollOffset();

    private:
        mux::runtime::tracker_ref<IInspectable> content{ tracking };
        double position;
    };
}
