// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/CandidateWindowBoundsChangedEventArgs/CandidateWindowBoundsChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextCompositionStartedEventArgs/TextCompositionStartedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextCompositionChangedEventArgs/TextCompositionChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextCompositionEndedEventArgs/TextCompositionEndedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"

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

    TextBox::~TextBox() { detach_input(); }

    void TextBox::input_scope()
    {
        auto scope = InputScope();
        auto names = scope ? scope.Names() : nullptr;
        auto value = names && names.Size() ? static_cast<::InputScope>(names.GetAt(0).NameValue()) : IS_DEFAULT;
        if (protectedInput && value != IS_NUMERIC_PIN) value = IS_PASSWORD;
        set_scope(inputWindow, value);
    }

    void TextBox::attach_input()
    {
        auto window = host() ? host()->window : nullptr;
        if (!window || window == inputWindow) return;
        detach_input();
        auto weak = std::make_unique<weak_ref<TextBox>>(get_weak());
        auto token = reinterpret_cast<UINT_PTR>(this);
        check_bool(SetWindowSubclass(window, input_proc, token, reinterpret_cast<DWORD_PTR>(weak.get())));
        weak.release();
        inputWindow = window;
        input_scope();
    }

    void TextBox::detach_input() noexcept
    {
        auto window = std::exchange(inputWindow, nullptr);
        if (!window) return;
        DWORD_PTR data{};
        auto token = reinterpret_cast<UINT_PTR>(this);
        if (GetWindowSubclass(window, input_proc, token, &data) && RemoveWindowSubclass(window, input_proc, token))
        {
            delete reinterpret_cast<weak_ref<TextBox>*>(data);
            set_scope(window, IS_DEFAULT);
        }
    }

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

    bool TextBox::input_message(UINT message, WPARAM w, LPARAM l)
    {
        if (message == WM_CHAR)
        {
            // Islands already route CharacterReceived through InputKeyboardSource.
            auto surface = host();
            if (!surface || !surface->root || get_self<Xaml::implementation::XamlRoot>(surface->root)->island) return false;
            return surface->character(char16_t(w));
        }
        if (protectedInput || message < WM_IME_STARTCOMPOSITION || message > WM_IME_KEYUP || IsReadOnly()) return false;
        switch (message)
        {
        case WM_IME_STARTCOMPOSITION:
            start_composition();
            position_ime();
            return true;
        case WM_IME_COMPOSITION:
        {
            InputContext context(inputWindow);
            if (!context.handle) return false;
            if (l & GCS_RESULTSTR) compose(context.string(GCS_RESULTSTR), -1, true);
            if (l & GCS_COMPSTR)
                compose(context.string(GCS_COMPSTR), ImmGetCompositionStringW(context.handle, GCS_CURSORPOS, nullptr, 0), false);
            return true;
        }
        case WM_IME_ENDCOMPOSITION:
            end_composition();
            return true;
        case WM_IME_NOTIFY:
            if (w == IMN_OPENCANDIDATE || w == IMN_CHANGECANDIDATE) candidate_changed(true);
            else if (w == IMN_CLOSECANDIDATE) candidate_changed(false);
            break;
        }
        return false;
    }

    void TextBox::start_composition()
    {
        if (composition) return;
        composition = State{ Text(), anchor, caret };
        compositionStart = SelectionStart();
        compositionLength = SelectionLength();
        raise<CompositionHandler<Controls::TextCompositionStartedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.TextBox.TextCompositionStarted", self().as<Controls::TextBox>(),
            make<TextCompositionStartedEventArgs>(compositionStart, compositionLength));
    }

    void TextBox::compose(hstring const& value, int32_t cursorPosition, bool commit)
    {
        start_composition();
        if (!composition) return;
        auto original = *composition;
        std::wstring next{ original.text };
        next.replace(compositionStart, std::abs(original.anchor - original.caret), value.c_str(), value.size());
        compositionLength = int32_t(value.size());
        if (commit)
        {
            // Keep the entire conversion as one undo record. Only the completed text is cancellable.
            auto first = compositionStart;
            composition.reset();
            auto changed = std::wstring_view(original.text) != std::wstring_view(next);
            if (changed && allow_text(hstring(next)))
            {
                if (undo.size() == 100) undo.erase(undo.begin());
                undo.push_back(original);
                redo.clear();
                history_changed();
                apply({ hstring(next), first + compositionLength, first + compositionLength }, Action::Compose);
            }
            else
            {
                compositionLength = std::abs(original.anchor - original.caret);
                apply(original, Action::Compose);
            }
            raise<CompositionHandler<Controls::TextCompositionEndedEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.TextBox.TextCompositionEnded", self().as<Controls::TextBox>(),
                make<TextCompositionEndedEventArgs>(first, compositionLength));
        }
        else
        {
            auto at = compositionStart + (cursorPosition < 0 ? compositionLength : std::min(cursorPosition, compositionLength));
            apply({ hstring(next), at, at }, Action::Compose);
            if (composition)
                raise<CompositionHandler<Controls::TextCompositionChangedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.TextBox.TextCompositionChanged", self().as<Controls::TextBox>(),
                    make<TextCompositionChangedEventArgs>(compositionStart, compositionLength));
        }
    }

    void TextBox::end_composition()
    {
        if (!composition) return;
        auto state = *composition;
        composition.reset();
        apply(state, Action::Compose);
        raise<CompositionHandler<Controls::TextCompositionEndedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.TextBox.TextCompositionEnded", self().as<Controls::TextBox>(),
            make<TextCompositionEndedEventArgs>(compositionStart, 0));
    }

    std::optional<std::pair<int32_t, int32_t>> TextBox::composition_range(bool target)
    {
        if (!composition) return std::nullopt;
        if (target)
        {
            InputContext context(inputWindow);
            std::vector<BYTE> attributes(compositionLength);
            if (!context.handle || ImmGetCompositionStringW(context.handle, GCS_COMPATTR, attributes.data(),
                DWORD(attributes.size())) != compositionLength) return std::nullopt;
            auto selected = [](BYTE attr) { return attr == ATTR_TARGET_CONVERTED || attr == ATTR_TARGET_NOTCONVERTED; };
            auto start = std::find_if(attributes.begin(), attributes.end(), selected);
            if (start == attributes.end()) return std::nullopt;
            auto finish = std::find_if_not(start, attributes.end(), selected);
            return std::pair{ compositionStart + int32_t(start - attributes.begin()), int32_t(finish - start) };
        }
        return std::pair{ compositionStart, compositionLength };
    }

    void TextBox::position_ime()
    {
        if (!composition) return;
        InputContext context(inputWindow);
        if (!context.handle) return;
        auto r = character(caret, false);
        auto pt = TransformToVisual(nullptr).TransformPoint({ r.X, r.Y });
        auto scale = XamlRoot().RasterizationScale();
        auto bottom = DesiredCandidateWindowAlignment() == Controls::CandidateWindowAlignment::BottomEdge ?
            TransformToVisual(nullptr).TransformPoint({ 0, float(ActualHeight()) }).Y : pt.Y + r.Height;
        CANDIDATEFORM form{};
        form.dwStyle = CFS_EXCLUDE;
        form.ptCurrentPos = { LONG(pt.X * scale), LONG(bottom * scale) };
        form.rcArea = { form.ptCurrentPos.x, LONG(pt.Y * scale), form.ptCurrentPos.x + 1, form.ptCurrentPos.y };
        ImmSetCandidateWindow(context.handle, &form);
    }

    void TextBox::candidate_changed(bool open)
    {
        Rect boundsInRoot{};
        if (open)
        {
            RECT area{};
            auto ime = ImmGetDefaultIMEWnd(inputWindow);
            if (!ime || !GetWindowRect(ime, &area)) return;
            MapWindowPoints(nullptr, inputWindow, reinterpret_cast<POINT*>(&area), 2);
            auto scale = XamlRoot().RasterizationScale();
            boundsInRoot = { float(area.left / scale), float(area.top / scale),
                float((area.right - area.left) / scale), float((area.bottom - area.top) / scale) };
        }
        if (candidateBounds == boundsInRoot) return;
        candidateBounds = boundsInRoot;
        raise<CompositionHandler<Controls::CandidateWindowBoundsChangedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.TextBox.CandidateWindowBoundsChanged", self().as<Controls::TextBox>(),
            make<CandidateWindowBoundsChangedEventArgs>(candidateBounds));
    }
}
