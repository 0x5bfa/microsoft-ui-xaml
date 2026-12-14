// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/winrt/Host.h"

namespace mux::runtime
{
    xaml::Controls::Control engaged_control(Visual);
    void tab_stops(Visual const& item, Visual const& current, Visuals& stops, std::set<Visual>& visited);
    void focus_removed(Host&, Visual const& subtree);
    bool focus_target(Host&, Visual, xaml::FocusState, xaml::Input::FocusNavigationDirection, bool requestActivation);
    bool retarget_removal(Host&, Visual const&, Visual&, xaml::FocusState&);
    bool focus_request(Host&, Visual const&, Visual&, xaml::FocusState&, xaml::Input::FocusNavigationDirection, winrt::guid);
    void focus_missing(Visual const&, xaml::Input::FocusNavigationDirection);
    void focus_changed(Visual const&, bool gained, winrt::guid);
}
