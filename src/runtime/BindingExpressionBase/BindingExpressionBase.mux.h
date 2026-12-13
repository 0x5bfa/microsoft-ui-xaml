// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Data.BindingExpressionBase.g.h"

namespace winrt::Microsoft::UI::Xaml::Data::implementation
{
    struct BindingExpressionBase : mux::runtime::Tracked<BindingExpressionBase, BindingExpressionBaseT<BindingExpressionBase, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {

    };
}
