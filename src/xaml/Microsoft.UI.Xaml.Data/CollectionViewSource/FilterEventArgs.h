// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.FilterEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct FilterEventArgs : mux::runtime::Tracked<FilterEventArgs,
        FilterEventArgsT<FilterEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit FilterEventArgs(mux::runtime::Object const& value);
        mux::runtime::Object Item() const;
        bool Accepted() const;
        void Accepted(bool value);

    private:
        mux::runtime::tracker_ref<mux::runtime::Object> item{ tracking };
        bool accepted{ true };
    };
}
