// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.ExecuteRequestedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandRequest.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct ExecuteRequestedEventArgs : mux::runtime::CommandRequest<ExecuteRequestedEventArgs,
        ExecuteRequestedEventArgsT<ExecuteRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using CommandRequest::CommandRequest;
    };
}
