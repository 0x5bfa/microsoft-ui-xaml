// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <atomic>
#include <cstdint>

namespace mux::runtime
{
    extern std::atomic<bool> xaml_api_trace_enabled;
    void write_xaml_public_api(bool start, void const* object, char const* method, std::int32_t result) noexcept;

    class XamlApiTrace
    {
    public:
        XamlApiTrace(void const* object, char const* method) noexcept :
            object(object), method(xaml_api_trace_enabled.load(std::memory_order_relaxed) ? method : nullptr)
        {
            if (this->method) write_xaml_public_api(true, object, this->method, 0);
        }

        ~XamlApiTrace() noexcept
        {
            if (method) write_xaml_public_api(false, object, method, result);
        }
        XamlApiTrace(XamlApiTrace const&) = delete;
        XamlApiTrace& operator=(XamlApiTrace const&) = delete;

        std::int32_t finish(std::int32_t error) noexcept { return result = error; }

    private:
        void const* object;
        char const* method;
        std::int32_t result{};
    };
}
