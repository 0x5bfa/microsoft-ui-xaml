// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "XamlResourceReferenceFailedEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct XamlResourceReferenceFailedEventArgs : mux::runtime::Tracked<XamlResourceReferenceFailedEventArgs, XamlResourceReferenceFailedEventArgsT<XamlResourceReferenceFailedEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        explicit XamlResourceReferenceFailedEventArgs(hstring const& message);
        hstring Message() const;
    private:
        hstring m_message;
    };
}
