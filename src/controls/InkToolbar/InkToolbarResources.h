// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.UI.Input.Inking.h>
#include <winrt/Windows.UI.ViewManagement.h>
#include <winrt/Windows.UI.Input.h>

namespace winrt::Microsoft::UI::Xaml::ink
{
    hstring String(std::wstring_view key);
    void Log(HRESULT error, wchar_t const* area) noexcept;
    void NotifyExpansion(UIElement const& button, Automation::ExpandCollapseState before, Automation::ExpandCollapseState after);

    template<class... Args>
    hstring Format(hstring const& format, Args... args)
    {
        DWORD_PTR arguments[] = { (DWORD_PTR)args... };
        wchar_t text[1024]{};
        auto length = FormatMessageW(FORMAT_MESSAGE_FROM_STRING | FORMAT_MESSAGE_ARGUMENT_ARRAY |
            FORMAT_MESSAGE_MAX_WIDTH_MASK, format.c_str(), 0, 0, text, ARRAYSIZE(text),
            reinterpret_cast<va_list*>(arguments));
        if (!length) throw_last_error();
        return hstring(text, length);
    }
}
