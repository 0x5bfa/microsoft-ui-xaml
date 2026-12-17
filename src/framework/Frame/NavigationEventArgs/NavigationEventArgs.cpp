// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Navigation.NavigationEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Navigation::implementation
{
    NavigationEventArgs::NavigationEventArgs(Navigation::PageStackEntry const& entry, Navigation::NavigationMode mode, mux::runtime::Object const& content) :
            type(entry.SourcePageType()), mode(mode)
        {
            parameter.set(entry.Parameter());
            transition.set(entry.NavigationTransitionInfo());
            page.set(content);
        }

    mux::runtime::TypeName NavigationEventArgs::SourcePageType() { tracking.check_thread(); return type; }

    Navigation::NavigationMode NavigationEventArgs::NavigationMode() { tracking.check_thread(); return mode; }

    mux::runtime::Object NavigationEventArgs::Parameter() { tracking.check_thread(); return parameter.get(); }

    NavigationEventArgs::Transition NavigationEventArgs::NavigationTransitionInfo() { tracking.check_thread(); return transition.get(); }

    mux::runtime::Object NavigationEventArgs::Content() { tracking.check_thread(); return page.get(); }

    NavigationEventArgs::Resource NavigationEventArgs::Uri() { tracking.check_thread(); return uri.get(); }

    void NavigationEventArgs::Uri(Resource const& value) { tracking.check_thread(); uri.set(value); }
}
