// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Controls.AnnotatedScrollBarDetailLabelRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AnnotatedScrollBarDetailLabelRequestedEventArgs : mux::runtime::Tracked<AnnotatedScrollBarDetailLabelRequestedEventArgs,
        AnnotatedScrollBarDetailLabelRequestedEventArgsT<AnnotatedScrollBarDetailLabelRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit AnnotatedScrollBarDetailLabelRequestedEventArgs(double offset) : position(offset) {}
        IInspectable Content() { return content.get(); }
        void Content(IInspectable const& value) { content.set(value); }
        double ScrollOffset() { return position; }

    private:
        mux::runtime::tracker_ref<IInspectable> content{ tracking };
        double position;
    };
}
