// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.Foundation.h>

namespace mux::runtime
{
    void trace_image_color_transform() noexcept;

    class DynamicTimelineTrace
    {
    public:
        DynamicTimelineTrace() noexcept;
        ~DynamicTimelineTrace() noexcept;
        DynamicTimelineTrace(DynamicTimelineTrace const&) = delete;
        DynamicTimelineTrace& operator=(DynamicTimelineTrace const&) = delete;

    private:
        bool started{};
    };

    class XamlLoadTrace
    {
    public:
        explicit XamlLoadTrace(winrt::Windows::Foundation::Uri const& uri) noexcept;
        ~XamlLoadTrace() noexcept;
        XamlLoadTrace(XamlLoadTrace const&) = delete;
        XamlLoadTrace& operator=(XamlLoadTrace const&) = delete;

    private:
        bool started{};
    };
}
