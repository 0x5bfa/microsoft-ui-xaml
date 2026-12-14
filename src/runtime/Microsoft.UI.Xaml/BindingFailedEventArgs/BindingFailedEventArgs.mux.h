// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "BindingFailedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct BindingFailedEventArgs : mux::runtime::Tracked<BindingFailedEventArgs, BindingFailedEventArgsT<BindingFailedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit BindingFailedEventArgs(hstring const& message) : m_message(message) {}
        hstring Message() const { return m_message; }
    private:
        hstring m_message;
    };
}
