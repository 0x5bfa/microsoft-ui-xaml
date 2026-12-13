// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Navigation.PageStackEntry.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Navigation::implementation
{
    struct PageStackEntry : generated::PageStackEntryT<PageStackEntry>
    {
        using Transition = Media::Animation::NavigationTransitionInfo;

        PageStackEntry(mux::runtime::TypeName const& type, Object const& value, Transition const& info)
        {
            if (type.Name.empty()) throw hresult_invalid_argument();
            initialize(SourcePageTypeDescriptor, box_value(type));
            parameter.set(value);
            transition.set(info);
        }

        Object Parameter() { tracking.check_thread(); return parameter.get(); }
        Transition NavigationTransitionInfo() { tracking.check_thread(); return transition.get(); }
        void set_transition(Transition const& value) { transition.set(value); }

        // A page stack entry may occur more than once in either stack of one frame.
        weak_ref<Controls::Frame> owner;

    private:
        mux::runtime::tracker_ref<Object> parameter{ tracking };
        mux::runtime::tracker_ref<Transition> transition{ tracking };
    };
}
