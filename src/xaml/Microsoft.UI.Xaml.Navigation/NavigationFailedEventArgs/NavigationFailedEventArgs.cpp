// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Navigation.NavigationFailedEventArgs.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Navigation::implementation
{
    NavigationFailedEventArgs::NavigationFailedEventArgs(mux::runtime::TypeName const& type, hresult error) : type(type), error(error) {}

    mux::runtime::TypeName NavigationFailedEventArgs::SourcePageType() { tracking.check_thread(); return type; }

    hresult NavigationFailedEventArgs::Exception() { tracking.check_thread(); return error; }

    bool NavigationFailedEventArgs::Handled() { tracking.check_thread(); return handled; }

    void NavigationFailedEventArgs::Handled(bool value) { tracking.check_thread(); handled = value; }
}
