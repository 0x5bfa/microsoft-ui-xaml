// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.BindingBase.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct BindingBase : mux::runtime::Tracked<BindingBase, BindingBaseT<BindingBase, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {

    };
}
