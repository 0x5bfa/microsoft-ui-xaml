// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/CandidateWindowBoundsChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextCompositionStartedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextCompositionChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextCompositionEndedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/XamlRoot/XamlRoot.h"

#include <bit>
#include <commctrl.h>
#include <imm.h>
#include <inputscope.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        struct InputContext
        {
            explicit InputContext(HWND value) : window(value), handle(value ? ImmGetContext(value) : nullptr) {}
            ~InputContext() { if (handle) ImmReleaseContext(window, handle); }
            HWND window;
            HIMC handle;

            hstring string(DWORD type) const
            {
                auto bytes = ImmGetCompositionStringW(handle, type, nullptr, 0);
                if (bytes <= 0) return {};
                std::wstring text(bytes / sizeof(wchar_t), L'\0');
                if (ImmGetCompositionStringW(handle, type, text.data(), bytes) != bytes) return {};
                return hstring(text);
            }
        };

        void set_scope(HWND window, ::InputScope scope) noexcept
        {
            if (auto module = GetModuleHandleW(L"msctf.dll"))
                if (auto set = std::bit_cast<decltype(&::SetInputScope)>(GetProcAddress(module, "SetInputScope")))
                    set(window, scope);
        }

        template<typename Args>
        using CompositionHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::TextBox, Args>;
    }

#define WINUI_XAML_FROM_TEXTBOXCOMPOSITION_1
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBox.cpp"
#undef WINUI_XAML_FROM_TEXTBOXCOMPOSITION_1

    LRESULT CALLBACK TextBox::input_proc(HWND window, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data) noexcept
    {
        auto weak = reinterpret_cast<weak_ref<TextBox>*>(data);
        auto owner = weak->get();
        if (msg == WM_NCDESTROY || !owner)
        {
            if (owner) owner->inputWindow = nullptr;
            if (RemoveWindowSubclass(window, input_proc, id)) delete weak;
        }
        else
        {
            try { if (owner->input_message(msg, w, l)) return 0; }
            catch (...) { return DefSubclassProc(window, msg, w, l); }
        }
        return DefSubclassProc(window, msg, w, l);
    }

#define WINUI_XAML_FROM_TEXTBOXCOMPOSITION_2
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBox.cpp"
#undef WINUI_XAML_FROM_TEXTBOXCOMPOSITION_2
}
