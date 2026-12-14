// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"

namespace mux::runtime
{
    // Substitute only the two string inserts used by Tabular. Column text is user data and
    // must not be interpreted again when it happens to contain another format specifier.
    inline winrt::hstring tabular_pair(winrt::hstring const& key, std::wstring_view pattern,
        winrt::hstring const& first, winrt::hstring const& second)
    {
        if (first.empty()) return second;
        if (second.empty()) return first;
        auto localized = tabular_string(key, pattern);
        std::wstring_view text{ localized };
        if (text.find(L"%1!s!") == text.npos || text.find(L"%2!s!") == text.npos) text = pattern;
        std::wstring result;
        while (!text.empty())
        {
            if (text.starts_with(L"%1!s!") || text.starts_with(L"%2!s!"))
            {
                auto const& value = text[1] == L'1' ? first : second;
                result.append(value.c_str(), value.size());
                text.remove_prefix(5);
            }
            else
            {
                result.push_back(text.front());
                text.remove_prefix(1);
            }
        }
        return winrt::hstring(result);
    }
}
