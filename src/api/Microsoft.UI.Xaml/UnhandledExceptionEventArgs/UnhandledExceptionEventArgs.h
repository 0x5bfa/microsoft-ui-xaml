// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "UnhandledExceptionEventArgs.g.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    struct UnhandledExceptionEventArgs : mux::runtime::Tracked<UnhandledExceptionEventArgs, UnhandledExceptionEventArgsT<UnhandledExceptionEventArgs, ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        UnhandledExceptionEventArgs(hresult code, hstring const& message) : m_code(code), m_message(message) {}
        hresult Exception() const { return m_code; }
        hstring Message() const { return m_message; }
        bool Handled() const { return m_handled; }
        void Handled(bool value) { m_handled = value; }
    private:
        hresult m_code;
        hstring m_message;
        bool m_handled{};
    };
}
