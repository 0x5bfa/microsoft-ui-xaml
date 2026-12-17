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

        NavigationEventArgs(Navigation::PageStackEntry const& entry, Navigation::NavigationMode mode, mux::runtime::Object const& content);

        mux::runtime::TypeName SourcePageType();
        Navigation::NavigationMode NavigationMode();
        mux::runtime::Object Parameter();
        Transition NavigationTransitionInfo();
        mux::runtime::Object Content();
        Resource Uri();
        void Uri(Resource const& value);

    private:
        mux::runtime::TypeName type;
        Navigation::NavigationMode mode;
        mux::runtime::tracker_ref<mux::runtime::Object> parameter{ tracking };
        mux::runtime::tracker_ref<Transition> transition{ tracking };
        mux::runtime::tracker_ref<mux::runtime::Object> page{ tracking };
        mux::runtime::tracker_ref<Resource> uri{ tracking };
    };
}
