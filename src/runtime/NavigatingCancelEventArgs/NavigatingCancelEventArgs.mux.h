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

        NavigatingCancelEventArgs(Navigation::PageStackEntry const& entry, Navigation::NavigationMode mode) :
            type(entry.SourcePageType()), mode(mode)
        {
            parameter.set(entry.Parameter());
            transition.set(entry.NavigationTransitionInfo());
        }

        mux::runtime::TypeName SourcePageType() { tracking.check_thread(); return type; }
        Navigation::NavigationMode NavigationMode() { tracking.check_thread(); return mode; }
        mux::runtime::Object Parameter() { tracking.check_thread(); return parameter.get(); }
        Transition NavigationTransitionInfo() { tracking.check_thread(); return transition.get(); }
        bool Cancel() { tracking.check_thread(); return canceled; }
        void Cancel(bool value) { tracking.check_thread(); canceled = value; }

    private:
        mux::runtime::TypeName type;
        Navigation::NavigationMode mode;
        mux::runtime::tracker_ref<mux::runtime::Object> parameter{ tracking };
        mux::runtime::tracker_ref<Transition> transition{ tracking };
        bool canceled{};
    };
}
