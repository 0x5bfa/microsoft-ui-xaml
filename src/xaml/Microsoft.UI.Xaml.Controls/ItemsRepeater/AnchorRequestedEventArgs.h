// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "Controls.AnchorRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct AnchorRequestedEventArgs : mux::runtime::Tracked<AnchorRequestedEventArgs,
        AnchorRequestedEventArgsT<AnchorRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Candidates = winrt::Windows::Foundation::Collections::IVector<Xaml::UIElement>;
        AnchorRequestedEventArgs(Xaml::UIElement const& root, Candidates const& values);

        Candidates AnchorCandidates();
        Xaml::UIElement Anchor();
        void Anchor(Xaml::UIElement const& value);

    private:
        weak_ref<Xaml::UIElement> content;
        mux::runtime::tracker_ref<Candidates> candidates{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> anchor{ tracking };
    };
}
