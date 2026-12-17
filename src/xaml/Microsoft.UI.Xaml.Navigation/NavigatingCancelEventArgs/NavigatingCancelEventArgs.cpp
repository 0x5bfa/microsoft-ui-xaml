// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Navigation.NavigatingCancelEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Navigation::implementation
{
    NavigatingCancelEventArgs::NavigatingCancelEventArgs(Navigation::PageStackEntry const& entry, Navigation::NavigationMode mode) :
            type(entry.SourcePageType()), mode(mode)
        {
            parameter.set(entry.Parameter());
            transition.set(entry.NavigationTransitionInfo());
        }

    mux::runtime::TypeName NavigatingCancelEventArgs::SourcePageType() { tracking.check_thread(); return type; }

    Navigation::NavigationMode NavigatingCancelEventArgs::NavigationMode() { tracking.check_thread(); return mode; }

    mux::runtime::Object NavigatingCancelEventArgs::Parameter() { tracking.check_thread(); return parameter.get(); }

    NavigatingCancelEventArgs::Transition NavigatingCancelEventArgs::NavigationTransitionInfo() { tracking.check_thread(); return transition.get(); }

    bool NavigatingCancelEventArgs::Cancel() { tracking.check_thread(); return canceled; }

    void NavigatingCancelEventArgs::Cancel(bool value) { tracking.check_thread(); canceled = value; }
}
