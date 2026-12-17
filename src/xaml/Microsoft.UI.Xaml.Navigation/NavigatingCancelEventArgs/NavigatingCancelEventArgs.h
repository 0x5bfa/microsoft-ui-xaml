// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Navigation.NavigatingCancelEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Navigation::implementation
{
    struct NavigatingCancelEventArgs : mux::runtime::Tracked<NavigatingCancelEventArgs,
        NavigatingCancelEventArgsT<NavigatingCancelEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Transition = Media::Animation::NavigationTransitionInfo;

        NavigatingCancelEventArgs(Navigation::PageStackEntry const& entry, Navigation::NavigationMode mode);

        mux::runtime::TypeName SourcePageType();
        Navigation::NavigationMode NavigationMode();
        mux::runtime::Object Parameter();
        Transition NavigationTransitionInfo();
        bool Cancel();
        void Cancel(bool value);

    private:
        mux::runtime::TypeName type;
        Navigation::NavigationMode mode;
        mux::runtime::tracker_ref<mux::runtime::Object> parameter{ tracking };
        mux::runtime::tracker_ref<Transition> transition{ tracking };
        bool canceled{};
    };
}
