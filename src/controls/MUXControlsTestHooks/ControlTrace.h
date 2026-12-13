// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <atomic>

namespace mux::runtime
{
    inline std::atomic_bool controlTracing{};

    bool control_trace_enabled(std::wstring_view type);
    void write_control_trace(Object const& sender, std::wstring_view type, std::wstring_view method,
        bool verbose, std::wstring_view detail);

    template<class T>
    void trace_control(T& sender, std::wstring_view type, std::wstring_view method, bool verbose = false,
        std::wstring_view detail = {})
    {
        if (controlTracing.load(std::memory_order_relaxed))
            write_control_trace(sender.get_strong().template as<Object>(), type, method, verbose, detail);
    }
}
