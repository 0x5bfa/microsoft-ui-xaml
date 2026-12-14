// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RichEditBox/RichEditBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextControlCopyingToClipboardEventArgs/TextControlCopyingToClipboardEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextControlCuttingToClipboardEventArgs/TextControlCuttingToClipboardEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextControlPasteEventArgs/TextControlPasteEventArgs.mux.h"
#include <bit>
#include <cmath>
#include <imm.h>
#include <inputscope.h>
#include <richedit.h>
#include <textserv.h>

extern "C" IMAGE_DOS_HEADER __ImageBase;

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        // WinUIEdit extensions to the SDK windowless RichEdit protocol.
        constexpr UINT setDpi = WM_USER + 328;
        constexpr UINT setInputScopes = WM_USER + 309;
        constexpr WPARAM disableAutoFormat = 64;
        constexpr LPARAM copyPlainText = 0x4000;
        constexpr DWORD cutRequested = 0x0721, copyRequested = 0x0722, pasteRequested = 0x0723;
        constexpr GUID textHostId{ 0x13e670f4, 0x1a5a, 0x11cf, { 0xab, 0xeb, 0, 0xaa, 0, 0xb6, 0x5e, 0xa1 } };
        constexpr GUID textHost2Id{ 0x13e670f5, 0x1a5a, 0x11cf, { 0xab, 0xeb, 0, 0xaa, 0, 0xb6, 0x5e, 0xa1 } };
        constexpr GUID servicesId{ 0x8d33f741, 0xcf58, 0x11ce, { 0xa8, 0x9d, 0, 0xaa, 0, 0x6c, 0xad, 0xc5 } };

        struct EditLibrary
        {
            PCreateTextServices create;
            PShutdownTextServices shutdown;

            EditLibrary()
            {
                // Ranges and documents handed to applications can outlive the control.
                // Keep the engine loaded, just as for other in-process WinRT providers.
                // The runtime can live outside the application's directory.
                HMODULE module{};
                std::wstring path(32768, L'\0');
                auto count = GetModuleFileNameW(reinterpret_cast<HMODULE>(&__ImageBase), path.data(), DWORD(path.size()));
                if (count && count < path.size())
                {
                    path.resize(count);
                    if (auto slash = path.find_last_of(L"\\/"); slash != std::wstring::npos)
                    {
                        path.replace(slash + 1, std::wstring::npos, L"WinUIEdit.dll");
                        module = LoadLibraryExW(path.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
                    }
                }
                if (!module) module = LoadLibraryExW(L"WinUIEdit.dll", nullptr, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
                if (!module) throw_last_error();
                create = std::bit_cast<PCreateTextServices>(GetProcAddress(module, "CreateTextServices"));
                shutdown = std::bit_cast<PShutdownTextServices>(GetProcAddress(module, "ShutdownTextServices"));
                if (!create || !shutdown)
                {
                    FreeLibrary(module);
                    throw hresult_error(HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));
                }
            }
        };

        EditLibrary const& library()
        {
            static EditLibrary const engine;
            return engine;
        }
    }

    // The engine is a windowless document. The XAML TextBox view owns input,
    // caret, selection rendering and scrolling, so it never activates a second
    // native window or a second set of IME and pointer handlers.
    struct RichEditBox::DocumentHost
    {
        struct Site final : ::ITextHost2
        {
            std::atomic<ULONG> refs{ 1 };
            weak_ref<RichEditBox> owner;
            CHARFORMAT2W font{};
            PARAFORMAT2 paragraph{};
            RECT bounds{ 0, 0, 1, 1 };
            DWORD bits{}, limit{ INFINITE };
            HWND window{};
            std::map<UINT, UI::Dispatching::DispatcherQueueTimer> timers;
            bool ready{};

            HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) noexcept override
            {
                if (!out) return E_POINTER;
                *out = nullptr;
                if (id == __uuidof(::IUnknown) || id == textHostId) *out = static_cast<::ITextHost*>(this);
                else if (id == textHost2Id) *out = static_cast<::ITextHost2*>(this);
                else return E_NOINTERFACE;
                AddRef();
                return S_OK;
            }
            ULONG STDMETHODCALLTYPE AddRef() noexcept override { return ++refs; }
            ULONG STDMETHODCALLTYPE Release() noexcept override
            {
                auto left = --refs;
                if (!left) delete this;
                return left;
            }

            HRESULT TxNotify(DWORD code, void* data) noexcept override
            {
                try
                {
                    auto target = owner.get();
                    if (!ready || !target) return S_OK;
                    if (code == EN_CHANGE)
                        target->notify_text(!data || (static_cast<CHANGENOTIFY*>(data)->dwChangeType & CN_TEXTCHANGED));
                    else if (code == EN_SELCHANGE) target->notify_selection();
                    else if (data && (code == cutRequested || code == copyRequested || code == pasteRequested))
                        *static_cast<bool*>(data) = target->clipboard(code == cutRequested ? WM_CUT : code == copyRequested ? WM_COPY : WM_PASTE);
                    return S_OK;
                }
                catch (...) { return to_hresult(); }
            }

            BOOL TxSetTimer(UINT id, UINT interval) noexcept override
            {
                try
                {
                    TxKillTimer(id);
                    auto target = owner.get();
                    auto queue = target ? target->DispatcherQueue() : nullptr;
                    if (!queue) return FALSE;
                    auto timer = queue.CreateTimer();
                    timer.Interval(std::chrono::milliseconds(std::max(1u, interval)));
                    timer.IsRepeating(true);
                    timer.Tick([weak = owner, id](auto const& sender, auto const&)
                    {
                        auto control = weak.get();
                        auto doc = control ? control->document : nullptr;
                        if (!doc || !doc->site->timers.contains(id) || doc->site->timers.at(id) != sender)
                            sender.Stop();
                        else doc->send(WM_TIMER, id);
                    });
                    timers.emplace(id, timer);
                    timer.Start();
                    return TRUE;
                }
                catch (...) { return FALSE; }
            }

            void TxKillTimer(UINT id) noexcept override
            {
                if (auto node = timers.extract(id))
                    try { node.mapped().Stop(); } catch (...) {}
            }

            HDC TxGetDC() override { return GetDC(nullptr); }
            INT TxReleaseDC(HDC dc) override { return ReleaseDC(nullptr, dc); }
            HRESULT TxGetClientRect(RECT* value) override { *value = bounds; return S_OK; }
            HRESULT TxGetViewInset(RECT* value) override { *value = {}; return S_OK; }
            HRESULT TxGetExtent(SIZEL* value) override
            {
                *value = { MulDiv(bounds.right, 2540, 96), MulDiv(bounds.bottom, 2540, 96) };
                return S_OK;
            }
            HRESULT TxGetCharFormat(CHARFORMATW const** value) override { *value = &font; return S_OK; }
            HRESULT TxGetParaFormat(PARAFORMAT const** value) override { *value = &paragraph; return S_OK; }
            HRESULT OnTxCharFormatChange(CHARFORMATW const* value) override
            {
                if (!value || value->cbSize < sizeof(CHARFORMATW)) return E_INVALIDARG;
                if (value->cbSize >= sizeof(font)) font = *static_cast<CHARFORMAT2W const*>(value);
                else static_cast<CHARFORMATW&>(font) = *value;
                font.cbSize = std::min(value->cbSize, UINT(sizeof(font)));
                return S_OK;
            }
            HRESULT OnTxParaFormatChange(PARAFORMAT const* value) override
            {
                if (!value || value->cbSize < sizeof(PARAFORMAT)) return E_INVALIDARG;
                if (value->cbSize >= sizeof(paragraph)) paragraph = *static_cast<PARAFORMAT2 const*>(value);
                else static_cast<PARAFORMAT&>(paragraph) = *value;
                paragraph.cbSize = std::min(value->cbSize, UINT(sizeof(paragraph)));
                return S_OK;
            }
            HRESULT TxGetMaxLength(DWORD* value) override { *value = limit; return S_OK; }
            HRESULT TxGetPropertyBits(DWORD mask, DWORD* value) override { *value = bits & mask; return S_OK; }
            HRESULT TxGetBackStyle(TXTBACKSTYLE* value) override { *value = TXTBACK_TRANSPARENT; return S_OK; }
            COLORREF TxGetSysColor(int index) override { return GetSysColor(index); }
            HRESULT TxGetScrollBars(DWORD* value) override { *value = 0; return S_OK; }
            HRESULT TxGetSelectionBarWidth(LONG* value) override { *value = 0; return S_OK; }
            HRESULT TxGetPasswordChar(TCHAR* value) override { *value = 0; return S_OK; }
            HRESULT TxGetAcceleratorPos(LONG* value) override { *value = -1; return S_OK; }
            BOOL map_point(POINT* point, bool toScreen) noexcept
            {
                try
                {
                    auto target = owner.get();
                    auto view = target ? target->input.get() : nullptr;
                    if (!view || !window || !point) return FALSE;
                    auto root = view.XamlRoot();
                    if (!root) return FALSE;
                    auto scale = root.RasterizationScale();
                    auto transform = view.TransformToVisual(nullptr);
                    auto local = *point;
                    if (!toScreen)
                    {
                        transform = transform.Inverse();
                        if (!transform || !ScreenToClient(window, &local)) return FALSE;
                    }
                    auto p = transform.TransformPoint(toScreen ?
                        winrt::Windows::Foundation::Point{ float(local.x), float(local.y) } :
                        winrt::Windows::Foundation::Point{ float(local.x / scale), float(local.y / scale) });
                    local = { std::lround(toScreen ? p.X * scale : p.X), std::lround(toScreen ? p.Y * scale : p.Y) };
                    if (toScreen && !ClientToScreen(window, &local)) return FALSE;
                    *point = local;
                    return TRUE;
                }
                catch (...) { return FALSE; }
            }
            BOOL TxScreenToClient(POINT* point) override { return map_point(point, false); }
            BOOL TxClientToScreen(POINT* point) override { return map_point(point, true); }
            HIMC TxImmGetContext() override { return window ? ImmGetContext(window) : nullptr; }
            void TxImmReleaseContext(HIMC context) override { if (window) ImmReleaseContext(window, context); }
            HRESULT TxActivate(LONG* old) override { *old = 0; return S_OK; }
            HRESULT TxDeactivate(LONG) override { return S_OK; }

            BOOL TxIsDoubleClickPending() override
            {
                MSG message{};
                return window && PeekMessageW(&message, window, WM_LBUTTONDBLCLK, WM_LBUTTONDBLCLK, PM_NOREMOVE);
            }
            HRESULT TxGetWindow(HWND* value) override { *value = window; return S_OK; }
            HRESULT TxGetWindowStyles(DWORD* style, DWORD* extended) override
            {
                // Windowless controls have no HWND styles of their own.
                *style = *extended = 0;
                return S_OK;
            }
            HRESULT TxGetHorzExtent(LONG* value) override { *value = bounds.right; return S_OK; }
            HPALETTE TxGetPalette() override { return nullptr; }
            HRESULT TxGetEastAsianFlags(LONG* flags) override { *flags = 0; return S_OK; }
            HRESULT TxGetEditStyle(DWORD item, DWORD* value) override
            {
                *value = 0;
                return item == TXES_ISDIALOG ? S_OK : S_FALSE;
            }
            void TxFreeTextServicesNotification() override { ready = false; }

            // No native viewport. EN_CHANGE and EN_SELCHANGE commit the changes to
            // the XAML layout. In particular, do not capture its HWND or move its caret.
            BOOL TxShowScrollBar(INT, BOOL) override { return FALSE; }
            BOOL TxEnableScrollBar(INT, INT) override { return FALSE; }
            BOOL TxSetScrollRange(INT, LONG, INT, BOOL) override { return FALSE; }
            BOOL TxSetScrollPos(INT, INT, BOOL) override { return FALSE; }
            BOOL TxCreateCaret(HBITMAP, INT, INT) override { return FALSE; }
            BOOL TxShowCaret(BOOL) override { return FALSE; }
            BOOL TxSetCaretPos(INT, INT) override { return FALSE; }
            void TxScrollWindowEx(INT, INT, LPCRECT, LPCRECT, HRGN, LPRECT, UINT) override {}
            void TxInvalidateRect(LPCRECT, BOOL) override {}
            void TxViewChange(BOOL) override {}
            void TxSetCapture(BOOL) override {}
            void TxSetCursor(HCURSOR, BOOL) override {}
            void TxSetFocus() override {}
            HRESULT TxSetForegroundWindow() override { return S_FALSE; }
            HCURSOR TxSetCursor2(HCURSOR, BOOL) override { return GetCursor(); }
            HRESULT TxShowDropCaret(BOOL, HDC, LPCRECT) override { return S_FALSE; }
            HRESULT TxDestroyCaret() override { return S_OK; }
        };

        com_ptr<Site> site;
        com_ptr<::ITextServices2> services;

        DocumentHost() { site.attach(new Site); }
        ~DocumentHost()
        {
            site->ready = false;
            site->owner = {};
            while (!site->timers.empty()) site->TxKillTimer(site->timers.begin()->first);
            // ShutdownTextServices consumes the reference on success.
            if (services && SUCCEEDED(library().shutdown(services.get()))) services.detach();
        }

        LRESULT send(UINT message, WPARAM w = 0, LPARAM l = 0)
        {
            LRESULT result{};
            check_hresult(services->TxSendMessage(message, w, l, &result));
            return result;
        }

        void start()
        {
            com_ptr<::IUnknown> unknown;
            // CreateTextServices borrows the site until ShutdownTextServices.
            check_hresult(library().create(nullptr, site.get(), unknown.put()));
            check_hresult(unknown->QueryInterface(servicesId, services.put_void()));
            send(setDpi, 96, 96);
            send(EM_SETEVENTMASK, 0, send(EM_GETEVENTMASK) | ENM_CHANGE | ENM_SELCHANGE);
            send(EM_SETLANGOPTIONS, 0, (send(EM_GETLANGOPTIONS) | IMF_IMEALWAYSSENDNOTIFY) & ~IMF_DUALFONT);
        }
    };

    RichEditBox::DocumentType RichEditBox::Document()
    {
        tracking.check_thread();
        if (!document)
        {
            document = std::make_shared<DocumentHost>();
            try
            {
                document->site->owner = get_weak();
                configure_document();
                document->start();
                configure_document(&ClipboardCopyFormatDescriptor);
                configure_document(&InputScopeDescriptor);
                document->site->ready = true;
            }
            catch (...) { document.reset(); throw; }
        }
        return document->services.as<DocumentType>();
    }

    void RichEditBox::configure_document(Property const* key)
    {
        auto current = document;
        if (!current) return;
        auto& site = *current->site;
        auto services = current->services;
        site.window = host() ? host()->window : nullptr;
        auto size = input.get();
        auto width = LONG(std::max(1., size ? size.ActualWidth() : ActualWidth()));
        auto height = LONG(std::max(1., size ? size.ActualHeight() : ActualHeight()));
        DWORD flags{};
        if (site.bounds.right != width || site.bounds.bottom != height)
        {
            site.bounds = { 0, 0, width, height };
            flags |= TXTBIT_CLIENTRECTCHANGE;
        }
        if (!key || key == &TextWrappingDescriptor || key == &AcceptsReturnDescriptor || key == &IsReadOnlyDescriptor)
        {
            bool wrap = TextWrapping() == Xaml::TextWrapping::Wrap;
            auto old = site.bits;
            site.bits = TXTBIT_RICHTEXT | TXTBIT_D2DDWRITE | TXTBIT_D2DSUBPIXELLINES | TXTBIT_SAVESELECTION |
                TXTBIT_DISABLEDRAG | (wrap ? TXTBIT_WORDWRAP : 0) | (AcceptsReturn() || wrap ? TXTBIT_MULTILINE : 0) |
                (IsReadOnly() ? TXTBIT_READONLY : 0);
            flags |= old ^ site.bits;
        }
        if (!key || key == &MaxLengthDescriptor)
        {
            site.limit = MaxLength() ? DWORD(MaxLength()) : INFINITE;
            flags |= TXTBIT_MAXLENGTHCHANGE;
        }
        if (!key || key == &FontSizeDescriptor || key == &FontFamilyDescriptor || key == &FontWeightDescriptor ||
            key == &FontStyleDescriptor || key == &ForegroundDescriptor)
        {
            auto& font = site.font;
            font = {};
            font.cbSize = sizeof(font);
            font.dwMask = CFM_FACE | CFM_SIZE | CFM_COLOR | CFM_CHARSET | CFM_BOLD | CFM_ITALIC | CFM_WEIGHT;
            font.yHeight = LONG(std::round((FontSize() > 0 ? FontSize() : 14.) * 15));
            auto family = FontFamily();
            auto name = family ? family.Source() : hstring{};
            wcsncpy_s(font.szFaceName, name.empty() || name == L"XamlAutoFontFamily" ? L"Segoe UI" : name.c_str(), _TRUNCATE);
            font.bCharSet = DEFAULT_CHARSET;
            font.wWeight = FontWeight().Weight;
            if (font.wWeight >= 700) font.dwEffects |= CFE_BOLD;
            if (FontStyle() != winrt::Windows::UI::Text::FontStyle::Normal) font.dwEffects |= CFE_ITALIC;
            if (auto brush = Foreground().try_as<Media::SolidColorBrush>())
            {
                auto color = brush.Color();
                font.crTextColor = RGB(color.R, color.G, color.B);
            }
            else font.dwEffects |= CFE_AUTOCOLOR;
            flags |= TXTBIT_CHARFORMATCHANGE;
        }
        if (!key || key == &TextAlignmentDescriptor || key == &FlowDirectionDescriptor)
        {
            auto& paragraph = site.paragraph;
            paragraph = {};
            paragraph.cbSize = sizeof(paragraph);
            paragraph.dwMask = PFM_ALIGNMENT | PFM_RTLPARA;
            paragraph.wAlignment = TextAlignment() == Xaml::TextAlignment::Center ? PFA_CENTER :
                TextAlignment() == Xaml::TextAlignment::Right ? PFA_RIGHT :
                TextAlignment() == Xaml::TextAlignment::Justify ? PFA_JUSTIFY : PFA_LEFT;
            if (FlowDirection() == Xaml::FlowDirection::RightToLeft) paragraph.wEffects = PFE_RTLPARA;
            flags |= TXTBIT_PARAFORMATCHANGE;
        }
        if (services && flags)
            check_hresult(services->OnTxPropertyBitsChange(flags, (site.bits & flags) |
                (flags & (TXTBIT_CHARFORMATCHANGE | TXTBIT_PARAFORMATCHANGE | TXTBIT_MAXLENGTHCHANGE | TXTBIT_CLIENTRECTCHANGE))));
        if (services && key == &ClipboardCopyFormatDescriptor)
        {
            auto options = current->send(EM_GETLANGOPTIONS);
            current->send(EM_SETLANGOPTIONS, 0, ClipboardCopyFormat() == RichEditClipboardFormat::PlainText ?
                options | copyPlainText : options & ~copyPlainText);
        }
        if (services && key == &InputScopeDescriptor)
        {
            std::vector<::InputScope> scopes;
            if (auto scope = InputScope())
                if (auto names = scope.Names())
                    for (auto const& name : names) scopes.push_back(static_cast<::InputScope>(name.NameValue()));
            bool url = !scopes.empty() && scopes.front() == IS_URL;
            current->send(EM_AUTOURLDETECT, url ? disableAutoFormat | AURL_ENABLEURL | AURL_ENABLEEAURLS : 0);
            current->send(setInputScopes, scopes.size(), reinterpret_cast<LPARAM>(scopes.data()));
        }
    }

    bool RichEditBox::clipboard(uint32_t message)
    {
        auto sender = self().as<Controls::RichEditBox>();
        if (message == WM_PASTE)
        {
            auto args = make<TextControlPasteEventArgs>();
            raise<Controls::TextControlPasteEventHandler>(L"Microsoft.UI.Xaml.Controls.RichEditBox.Paste", sender, args);
            return args.Handled();
        }
        if (message == WM_CUT)
        {
            auto args = make<TextControlCuttingToClipboardEventArgs>();
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::RichEditBox, Controls::TextControlCuttingToClipboardEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.RichEditBox.CuttingToClipboard", sender, args);
            return args.Handled();
        }
        auto args = make<TextControlCopyingToClipboardEventArgs>();
        raise<winrt::Windows::Foundation::TypedEventHandler<Controls::RichEditBox, Controls::TextControlCopyingToClipboardEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.RichEditBox.CopyingToClipboard", sender, args);
        return args.Handled();
    }
}
