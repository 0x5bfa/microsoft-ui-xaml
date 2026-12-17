// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Navigation.NavigationFailedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Navigation::implementation
{
    struct NavigationFailedEventArgs : mux::runtime::Tracked<NavigationFailedEventArgs,
        NavigationFailedEventArgsT<NavigationFailedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        NavigationFailedEventArgs(mux::runtime::TypeName const& type, hresult error);

        mux::runtime::TypeName SourcePageType();
        hresult Exception();
        bool Handled();
        void Handled(bool value);

    private:
        mux::runtime::TypeName type;
        hresult error;
        bool handled{};
    };
}
