// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "xaml/Microsoft.UI.Xaml/UIElement/UIElement.h"
#include "Controls.ScrollingAnchorRequestedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct ScrollingAnchorRequestedEventArgs : mux::runtime::Tracked<ScrollingAnchorRequestedEventArgs,
        ScrollingAnchorRequestedEventArgsT<ScrollingAnchorRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Candidates = winrt::Windows::Foundation::Collections::IVector<Xaml::UIElement>;
        ScrollingAnchorRequestedEventArgs(Xaml::UIElement const& root, Candidates const& values);

        Candidates AnchorCandidates();
        Xaml::UIElement AnchorElement();
        void AnchorElement(Xaml::UIElement const& value);

    private:
        weak_ref<Xaml::UIElement> content;
        mux::runtime::tracker_ref<Candidates> candidates{ tracking };
        mux::runtime::tracker_ref<Xaml::UIElement> anchor{ tracking };
    };
}
