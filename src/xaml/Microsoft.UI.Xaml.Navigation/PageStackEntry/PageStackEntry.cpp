// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Navigation.PageStackEntry.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Navigation::implementation
{
    PageStackEntry::PageStackEntry(mux::runtime::TypeName const& type, Object const& value, Transition const& info)
    {
            if (type.Name.empty()) throw hresult_invalid_argument();
            initialize(SourcePageTypeDescriptor, box_value(type));
            parameter.set(value);
            transition.set(info);
        }

    PageStackEntry::Object PageStackEntry::Parameter() { tracking.check_thread(); return parameter.get(); }

    PageStackEntry::Transition PageStackEntry::NavigationTransitionInfo() { tracking.check_thread(); return transition.get(); }

    void PageStackEntry::set_transition(Transition const& value) { transition.set(value); }
}
