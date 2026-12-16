// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "XamlEtw.h"

#include <Windows.h>
#include "Microsoft-Windows-XAML-ETW.h"

namespace
{
    struct XamlEtwProviders
    {
        XamlEtwProviders() noexcept
        {
            EventRegisterMicrosoft_Windows_XAML();
            EventRegisterMicrosoft_Windows_XAML_Diagnostics();
        }

        ~XamlEtwProviders() noexcept
        {
            EventUnregisterMicrosoft_Windows_XAML_Diagnostics();
            EventUnregisterMicrosoft_Windows_XAML();
        }
    };

    XamlEtwProviders providers;
}

namespace mux::runtime
{
    XamlLoadTrace::XamlLoadTrace(winrt::Windows::Foundation::Uri const& uri) noexcept
    {
        if (!EventEnabledApplicationLoadComponentBegin()) return;
        try
        {
            started = (TraceApplicationLoadComponentBegin(uri.AbsoluteCanonicalUri().c_str())) == ERROR_SUCCESS;
        }
        catch (...)
        {
            // A diagnostic query must not change how LoadComponent handles the URI.
        }
    }

    XamlLoadTrace::~XamlLoadTrace() noexcept
    {
        if (started) TraceApplicationLoadComponentEnd();
    }
}
