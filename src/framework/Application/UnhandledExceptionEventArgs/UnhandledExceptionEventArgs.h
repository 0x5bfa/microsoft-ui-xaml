// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "UnhandledExceptionEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct UnhandledExceptionEventArgs : mux::runtime::Tracked<UnhandledExceptionEventArgs, UnhandledExceptionEventArgsT<UnhandledExceptionEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        UnhandledExceptionEventArgs(hresult code, hstring const& message);
        hresult Exception() const;
        hstring Message() const;
        bool Handled() const;
        void Handled(bool value);
    private:
        hresult m_code;
        hstring m_message;
        bool m_handled{};
    };
}
