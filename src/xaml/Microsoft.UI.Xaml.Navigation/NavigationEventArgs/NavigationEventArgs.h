// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Navigation.NavigationEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Navigation::implementation
{
    struct NavigationEventArgs : mux::runtime::Tracked<NavigationEventArgs,
        NavigationEventArgsT<NavigationEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using Transition = Media::Animation::NavigationTransitionInfo;
        using Resource = winrt::Windows::Foundation::Uri;

        NavigationEventArgs(Navigation::PageStackEntry const& entry, Navigation::NavigationMode mode, mux::runtime::Object const& content) :
            type(entry.SourcePageType()), mode(mode)
        {
            parameter.set(entry.Parameter());
            transition.set(entry.NavigationTransitionInfo());
            page.set(content);
        }

        mux::runtime::TypeName SourcePageType() { tracking.check_thread(); return type; }
        Navigation::NavigationMode NavigationMode() { tracking.check_thread(); return mode; }
        mux::runtime::Object Parameter() { tracking.check_thread(); return parameter.get(); }
        Transition NavigationTransitionInfo() { tracking.check_thread(); return transition.get(); }
        mux::runtime::Object Content() { tracking.check_thread(); return page.get(); }
        Resource Uri() { tracking.check_thread(); return uri.get(); }
        void Uri(Resource const& value) { tracking.check_thread(); uri.set(value); }

    private:
        mux::runtime::TypeName type;
        Navigation::NavigationMode mode;
        mux::runtime::tracker_ref<mux::runtime::Object> parameter{ tracking };
        mux::runtime::tracker_ref<Transition> transition{ tracking };
        mux::runtime::tracker_ref<mux::runtime::Object> page{ tracking };
        mux::runtime::tracker_ref<Resource> uri{ tracking };
    };
}
