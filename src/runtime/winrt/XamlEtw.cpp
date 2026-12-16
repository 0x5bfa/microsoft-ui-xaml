// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "XamlEtw.h"
#include "XamlApiTrace.h"

#include <Windows.h>
#include <TraceLoggingProvider.h>

namespace
{
    void NTAPI update_xaml_api_trace(LPCGUID, ULONG control, UCHAR, ULONGLONG, ULONGLONG,
        PEVENT_FILTER_DESCRIPTOR, PVOID context) noexcept;
}

#define MCGEN_PRIVATE_ENABLE_CALLBACK_V2 update_xaml_api_trace
#include "Microsoft-Windows-XAML-ETW.h"
#undef MCGEN_PRIVATE_ENABLE_CALLBACK_V2

TRACELOGGING_DEFINE_PROVIDER(g_xamlPublicApi, "Microsoft-Windows-XAML",
    (0x531a35ab, 0x63ce, 0x4bcf, 0xaa, 0x98, 0xf8, 0x8c, 0x7a, 0x89, 0xe4, 0x55));

std::atomic<bool> mux::runtime::xaml_api_trace_enabled{};

namespace
{
    void NTAPI update_xaml_api_trace(LPCGUID, ULONG control, UCHAR, ULONGLONG, ULONGLONG,
        PEVENT_FILTER_DESCRIPTOR, PVOID context) noexcept
    {
        if (context == &WINDOWS_UI_XAML_ETW_PROVIDER_Context &&
            (control == EVENT_CONTROL_CODE_ENABLE_PROVIDER || control == EVENT_CONTROL_CODE_DISABLE_PROVIDER))
            mux::runtime::xaml_api_trace_enabled.store(EventEnabledApiFunctionCallStart() != 0, std::memory_order_relaxed);
    }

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
    void trace_image_color_transform() noexcept
    {
        TraceImageUsesColorTransformInfo();
    }

    DynamicTimelineTrace::DynamicTimelineTrace() noexcept
    {
        started = EventEnabledDynamicTimelineBegin() && TraceDynamicTimelineBegin_AssumeEnabled() == ERROR_SUCCESS;
    }

    DynamicTimelineTrace::~DynamicTimelineTrace() noexcept
    {
        if (started) TraceDynamicTimelineEnd();
    }

    void write_xaml_public_api(bool start, void const* object, char const* method, std::int32_t result) noexcept
    {
        struct PublicApiRegistration
        {
            PublicApiRegistration() noexcept { TraceLoggingRegister(g_xamlPublicApi); }
            ~PublicApiRegistration() { TraceLoggingUnregister(g_xamlPublicApi); }
        };
        static PublicApiRegistration registration;
        TraceLoggingWrite(g_xamlPublicApi, "PublicApiCall",
            TraceLoggingBoolean(start, "IsStart"),
            TraceLoggingUInt64(reinterpret_cast<std::uintptr_t>(object), "ObjectPointer"),
            TraceLoggingString(method, "MethodName"),
            TraceLoggingUInt32(static_cast<std::uint32_t>(result), "HR"),
            TraceLoggingLevel(5));
    }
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
