// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#define NOMINMAX
#include <windows.h>
#undef GetCurrentTime
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Microsoft.UI.Interop.h>
#include <winrt/Microsoft.UI.Content.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Hosting.h>
#include <winrt/Microsoft.UI.Xaml.Input.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>

namespace
{
    using namespace winrt;
    namespace ui = Microsoft::UI;
    namespace xaml = ui::Xaml;
    namespace controls = xaml::Controls;
    namespace hosting = xaml::Hosting;
    using Source = hosting::DesktopWindowXamlSource;
    using Reason = hosting::XamlSourceFocusNavigationReason;
    constexpr int addIsland = 101, clearIslands = 102;
    constexpr UINT closeIsland = WM_APP + 1;

    std::filesystem::path module_path(HMODULE module)
    {
        wchar_t path[32768];
        auto length = GetModuleFileNameW(module, path, ARRAYSIZE(path));
        check_bool(length && length < ARRAYSIZE(path));
        return path;
    }

    struct Island
    {
        unsigned id;
        Source source;
        HWND window;
        Source::TakeFocusRequested_revoker focus;
    };

    struct DesktopWindow
    {
        HWND window{}, add{}, clear{}, status{};
        std::vector<Island> islands;
        unsigned serial{};
        guid focusRequest{};

        void create_toolbar()
        {
            auto control = [&](wchar_t const* type, wchar_t const* text, int id, int left, int width)
            {
                auto handle = check_pointer(CreateWindowW(type, text, WS_CHILD | WS_VISIBLE |
                    (id ? WS_TABSTOP | BS_PUSHBUTTON : SS_CENTERIMAGE), left, 12, width, 32,
                    window, reinterpret_cast<HMENU>(INT_PTR(id)), GetModuleHandleW(nullptr), nullptr));
                SendMessageW(handle, WM_SETFONT, WPARAM(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
                return handle;
            };
            add = control(L"BUTTON", L"&Add island", addIsland, 16, 122);
            clear = control(L"BUTTON", L"&Clear all", clearIslands, 146, 104);
            status = control(L"STATIC", L"", 0, 268, 500);
        }

        void arrange()
        {
            if (!status) return;
            RECT bounds{};
            check_bool(GetClientRect(window, &bounds));
            auto count = static_cast<int>(islands.size());
            auto label = std::to_wstring(count) + (count == 1 ? L" island" : L" islands") +
                L"     |     WinUI.Candidate.dll";
            SetWindowTextW(status, label.c_str());
            EnableWindow(clear, count > 0);
            if (!count || bounds.right <= 0 || bounds.bottom <= 56) return;

            int columns = count > 1 && bounds.right >= 740 ? 2 : 1;
            int rows = (count + columns - 1) / columns;
            int width = bounds.right / columns;
            int height = (bounds.bottom - 56) / rows;
            for (int i = 0; i < count; ++i)
            {
                auto bridge = islands[i].source.SiteBridge();
                bridge.MoveAndResize({ (i % columns) * width, 56 + (i / columns) * height,
                    std::max(1, width), std::max(1, height) });
                bridge.Show();
            }
        }

        bool move_focus(HWND from, bool previous)
        {
            auto next = GetNextDlgTabItem(window, from, previous);
            if (!next || next == from) return false;
            for (auto const& item : islands)
            {
                if (item.window != next) continue;
                hosting::XamlSourceFocusNavigationRequest request(previous ? Reason::Last : Reason::First);
                focusRequest = request.CorrelationId();
                return item.source.NavigateFocus(request).WasFocusMoved();
            }
            SetFocus(next);
            return true;
        }

        void add_source()
        {
            Source source;
            source.Initialize(ui::GetWindowIdFromWindow(window));
            auto child = check_pointer(ui::GetWindowFromWindowId(source.SiteBridge().WindowId()));
            SetWindowLongPtrW(child, GWL_STYLE, GetWindowLongPtrW(child, GWL_STYLE) | WS_TABSTOP);
            auto focus = source.TakeFocusRequested(auto_revoke,
                [this, child](auto const&, hosting::DesktopWindowXamlSourceTakeFocusRequestedEventArgs const& args)
                {
                    auto request = args.Request();
                    if (request.CorrelationId() == focusRequest) return;
                    auto reason = request.Reason();
                    move_focus(child, reason == Reason::Last || reason == Reason::Left || reason == Reason::Up);
                });

            xaml::ResourceDictionary resources;
            resources.Source(Windows::Foundation::Uri(L"ms-appx:///System/IslandCard.xaml"));
            auto key = box_value(L"Card");
            auto card = resources.Lookup(key).as<controls::Border>();
            resources.Remove(key);
            auto panel = card.Child().as<controls::ScrollViewer>().Content().as<controls::StackPanel>();
            auto id = ++serial;
            bool rtl = id % 2 == 0;
            if (rtl)
            {
                panel.FlowDirection(xaml::FlowDirection::RightToLeft);
                source.ShouldConstrainPopupsToWorkArea(false);
            }
            controls::TextBlock title;
            title.FontSize(24);
            title.Text(L"XAML Island " + std::to_wstring(id) + (rtl ? L"   RTL" : L"   LTR"));
            controls::TextBox edit;
            edit.Header(box_value(L"Message"));
            edit.Text(L"Hello from WinUI");
            controls::ComboBox choices;
            choices.Header(box_value(L"Item"));
            choices.Items().Append(box_value(L"Item 1"));
            choices.Items().Append(box_value(L"Item 2"));
            choices.SelectedIndex(0);
            controls::Button dialog;
            dialog.Content(box_value(L"Show message"));
            dialog.Click([owner = window, text = make_weak(edit), choice = make_weak(choices)](auto const&, auto const&)
            {
                auto input = text.get();
                auto selected = choice.get();
                if (input && selected) MessageBoxW(owner, input.Text().c_str(),
                    unbox_value_or<hstring>(selected.SelectedItem(), L"XAML Island").c_str(), MB_OK | MB_ICONINFORMATION);
            });
            controls::Button close;
            close.Content(box_value(L"Close this island"));
            // Release the source after its routed Click handler returns.
            close.Click([owner = window, id](auto const&, auto const&) { PostMessageW(owner, closeIsland, id, 0); });
            panel.Children().Append(title);
            panel.Children().Append(edit);
            panel.Children().Append(choices);
            panel.Children().Append(dialog);
            panel.Children().Append(close);
            source.Content(card);
            islands.push_back({ id, source, child, std::move(focus) });
            arrange();
        }

        void remove(unsigned id)
        {
            auto it = std::find_if(islands.begin(), islands.end(), [id](auto const& item) { return item.id == id; });
            if (it == islands.end()) return;
            it->focus.revoke();
            if (it->source.HasFocus()) SetFocus(add);
            it->source.Content(nullptr);
            it->source.Close();
            islands.erase(it);
            arrange();
        }

        void clear_sources()
        {
            SetFocus(add);
            for (auto& item : islands)
            {
                item.focus.revoke();
                item.source.Content(nullptr);
                item.source.Close();
            }
            islands.clear();
            arrange();
        }

        static LRESULT CALLBACK procedure(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) noexcept
        {
            auto self = reinterpret_cast<DesktopWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
            if (message == WM_NCCREATE)
            {
                self = static_cast<DesktopWindow*>(reinterpret_cast<CREATESTRUCTW*>(lparam)->lpCreateParams);
                self->window = hwnd;
                SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            }
            try
            {
                if (self) switch (message)
                {
                case WM_COMMAND:
                    if (LOWORD(wparam) == addIsland) self->add_source();
                    else if (LOWORD(wparam) == clearIslands) self->clear_sources();
                    return 0;
                case closeIsland: self->remove(static_cast<unsigned>(wparam)); return 0;
                case WM_SIZE: self->arrange(); return 0;
                case WM_CLOSE: PostQuitMessage(0); return 0;
                }
            }
            catch (...)
            {
                MessageBoxW(hwnd, to_message().c_str(), L"XAML Islands", MB_OK | MB_ICONERROR);
                return 0;
            }
            return DefWindowProcW(hwnd, message, wparam, lparam);
        }

        void exercise_sources()
        {
            auto verify = [&](unsigned id, xaml::FlowDirection direction)
            {
                auto const& island = islands.back();
                auto scroll = island.source.Content().as<controls::Border>().Child().as<controls::ScrollViewer>();
                auto panel = scroll.Content().as<controls::StackPanel>();
                auto title = panel.Children().GetAt(panel.Children().Size() - 5).as<controls::TextBlock>();
                if (island.id != id || !IsWindow(island.window) || panel.FlowDirection() != direction ||
                    !std::wstring_view(title.Text()).starts_with(L"XAML Island " + std::to_wstring(id)))
                {
                    throw hresult_error(E_FAIL, L"The island content was not recreated from the sample resources.");
                }
            };
            verify(1, xaml::FlowDirection::LeftToRight);
            add_source();
            verify(2, xaml::FlowDirection::RightToLeft);
            auto closed = islands.front().window;
            remove(1);
            if (islands.size() != 1 || IsWindow(closed))
                throw hresult_error(E_FAIL, L"Removing an island did not close its child window.");
            clear_sources();
            if (!islands.empty())
                throw hresult_error(E_FAIL, L"Clearing the window left an island attached.");
            add_source();
            verify(3, xaml::FlowDirection::LeftToRight);
        }

        void run(HINSTANCE instance, int show, bool smoke)
        {
            WNDCLASSW type{};
            type.hInstance = instance;
            type.lpszClassName = L"WinUICppIslands";
            type.lpfnWndProc = procedure;
            type.hCursor = LoadCursor(nullptr, IDC_ARROW);
            type.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
            check_bool(RegisterClassW(&type));
            check_pointer(CreateWindowW(type.lpszClassName, L"WinUI  |  XAML Islands",
                WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 940, 580, nullptr, nullptr, instance, this));
            create_toolbar();
            add_source();
            if (smoke)
            {
                exercise_sources();
            }
            else
            {
                ShowWindow(window, show);
                SetFocus(add);
                MSG message{};
                while (auto result = GetMessageW(&message, nullptr, 0, 0))
                {
                    if (result == -1) throw_last_error();
                    auto focused = GetFocus();
                    if (focused == add || focused == clear)
                    {
                        if (message.message == WM_KEYDOWN && message.wParam == VK_TAB &&
                            move_focus(focused, (GetKeyState(VK_SHIFT) & 0x8000) != 0)) continue;
                        if (IsDialogMessageW(window, &message)) continue;
                    }
                    TranslateMessage(&message);
                    DispatchMessageW(&message);
                }
            }
            clear_sources();
            check_bool(DestroyWindow(window));
            check_bool(UnregisterClassW(type.lpszClassName, instance));
        }
    };
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR command, int show) try
{
    bool smoke = std::wstring_view(command) == L"--smoke-test";
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    {
        auto queue = winrt::Microsoft::UI::Dispatching::DispatcherQueueController::CreateOnCurrentThread();
        for (int iteration = 0; iteration < (smoke ? 2 : 1); ++iteration)
        {
            auto manager = winrt::Microsoft::UI::Xaml::Hosting::WindowsXamlManager::InitializeForCurrentThread();
            auto runtime = winrt::check_pointer(GetModuleHandleW(L"WinUI.Candidate.dll"));
            auto directory = module_path(nullptr).parent_path();
            if (GetModuleHandleW(L"Microsoft.UI.Xaml.dll") || module_path(runtime) != directory / L"WinUI.Candidate.dll" ||
                !std::filesystem::exists(directory / L"System" / L"IslandCard.xbf"))
                throw winrt::hresult_error(E_UNEXPECTED, L"Expected the local runtime and IslandCard.xbf.");
            DesktopWindow{}.run(instance, show, smoke);
            manager.Close();
        }
        queue.ShutdownQueue();
    }
    winrt::clear_factory_cache();
    winrt::uninit_apartment();
    return 0;
}
catch (...)
{
    auto code = winrt::to_hresult();
    if (std::wstring_view(command) == L"--smoke-test")
        std::fwprintf(stderr, L"%ls\n", winrt::to_message().c_str());
    else
        MessageBoxW(nullptr, winrt::to_message().c_str(), L"XAML Islands", MB_OK | MB_ICONERROR);
    return code.value;
}
