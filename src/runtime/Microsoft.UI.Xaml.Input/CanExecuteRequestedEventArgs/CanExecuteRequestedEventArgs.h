// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "Input.CanExecuteRequestedEventArgs.g.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandRequest.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    struct CanExecuteRequestedEventArgs : mux::runtime::CommandRequest<CanExecuteRequestedEventArgs,
        CanExecuteRequestedEventArgsT<CanExecuteRequestedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        using CommandRequest::CommandRequest;

        bool CanExecute() { return m_canExecute; }
        void CanExecute(bool value) { m_canExecute = value; }

    private:
        bool m_canExecute{ true };
    };
}
