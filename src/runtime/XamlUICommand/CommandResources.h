// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace mux::runtime
{
    // LoadString resolves the language of the current module's MUI resources.
    // Hosts without a resource satellite use the original en-US strings.
    inline winrt::hstring command_string(UINT id, wchar_t const* fallback)
    {
        static HMODULE const module = []
        {
            HMODULE handle{};
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&command_string), &handle);
            return handle;
        }();

        wchar_t* value{};
        int length = module ? LoadStringW(module, id, reinterpret_cast<LPWSTR>(&value), 0) : 0;
        return length ? winrt::hstring(value, static_cast<uint32_t>(length)) : winrt::hstring(fallback);
    }
}
