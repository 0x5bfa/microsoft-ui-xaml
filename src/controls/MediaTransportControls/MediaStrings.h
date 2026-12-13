// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace mux::runtime::media
{
    inline winrt::hstring resource(UINT id, wchar_t const* fallback)
    {
        wchar_t* text{};
        auto count = LoadStringW(reinterpret_cast<HMODULE>(&__ImageBase), id, reinterpret_cast<LPWSTR>(&text), 0);
        return count > 0 ? winrt::hstring(text, static_cast<uint32_t>(count)) : winrt::hstring(fallback);
    }

    inline winrt::hstring position_text(winrt::Windows::Foundation::TimeSpan time)
    {
        auto total = std::max<int64_t>(0, time.count() / 10000000) % 86400;
        auto component = [](UINT id, int64_t value, wchar_t const* single, wchar_t const* plural)
        {
            std::wstring text{ resource(id + (value != 1), value == 1 ? single : plural) };
            if (auto index = text.find(L"%1"); index != std::wstring::npos) text.replace(index, 2, std::to_wstring(value));
            return text;
        };
        auto hours = total / 3600;
        auto minutes = component(5600, total / 60 % 60, L"%1 minute", L"%1 minutes");
        auto seconds = component(5602, total % 60, L"%1 second", L"%1 seconds");
        std::wstring result{ hours ? resource(5605, L"position %1 %2 %3") : resource(5604, L"position %1 %2") };
        auto substitute = [&](wchar_t const* name, std::wstring const& value)
        {
            if (auto index = result.find(name); index != std::wstring::npos) result.replace(index, 2, value);
        };
        if (hours) substitute(L"%1", component(5598, hours, L"%1 hour", L"%1 hours"));
        substitute(hours ? L"%2" : L"%1", minutes);
        substitute(hours ? L"%3" : L"%2", seconds);
        return winrt::hstring(result);
    }
}
