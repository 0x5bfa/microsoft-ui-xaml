// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "framework/ResourceLoader/strings/Strings.h"
#include "controls/TextBox/TextBox.h"
#include "controls/TextBox/ContextMenuEventArgs.h"
#include "controls/TextBox/TextControlCopyingToClipboardEventArgs.h"
#include "controls/TextBox/TextControlCuttingToClipboardEventArgs.h"
#include "controls/TextBox/TextControlPasteEventArgs.h"
#include <imm.h>
#include <cwctype>
#include <inputpaneinterop.h>
#include <winrt/Windows.UI.ViewManagement.h>

#pragma comment(lib, "imm32.lib")

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace transfer = winrt::Windows::ApplicationModel::DataTransfer;
    using mux::runtime::Key;

    namespace
    {
        void show_input_pane(HWND window)
        {
            if (!window) return;
            using Pane = winrt::Windows::UI::ViewManagement::InputPane;
            if (auto factory = try_get_activation_factory<Pane, ::IInputPaneInterop>())
            {
                Pane pane{ nullptr };
                if (SUCCEEDED(factory->GetForWindow(GetAncestor(window, GA_ROOT), guid_of<Pane>(), put_abi(pane))) && pane)
                    pane.TryShow();
            }
        }

        int32_t boundary(std::wstring_view text, int32_t pos, bool forward, bool word)
        {
            auto length = int32_t(text.size());
            pos = std::clamp(pos, 0, length);
            auto pair = [&]
            {
                return pos > 0 && pos < length &&
                    ((IS_HIGH_SURROGATE(text[pos - 1]) && IS_LOW_SURROGATE(text[pos])) ||
                     (text[pos - 1] == L'\r' && text[pos] == L'\n'));
            };
            if (forward && pos < length)
            {
                ++pos;
                if (pair()) ++pos;
                if (word)
                {
                    while (pos < length && !iswspace(text[pos - 1]) && !iswspace(text[pos])) ++pos;
                    while (pos < length && iswspace(text[pos])) ++pos;
                }
            }
            else if (!forward && pos > 0)
            {
                --pos;
                if (pair()) --pos;
                if (word)
                {
                    while (pos > 0 && iswspace(text[pos])) --pos;
                    while (pos > 0 && !iswspace(text[pos - 1])) --pos;
                }
            }
            return pos;
        }
    }

#define WINUI_XAML_FROM_TEXTBOXINPUT
#include "controls/TextBox/TextBox.cpp"
#undef WINUI_XAML_FROM_TEXTBOXINPUT
}
