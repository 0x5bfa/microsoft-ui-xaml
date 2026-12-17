// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/base.h>
#include <string_view>

namespace mux::runtime
{
    enum class StringTable { Core, Phone };

    winrt::hstring localized_string(winrt::hstring const& key, std::wstring_view fallback);
    winrt::hstring localized_string(uint32_t id, std::wstring_view fallback, StringTable table = StringTable::Core);
    winrt::hstring tabular_string(winrt::hstring const& key, std::wstring_view fallback);
}
