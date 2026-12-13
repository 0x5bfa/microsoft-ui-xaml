// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#define NOMINMAX
#include <windows.h>
#include <activation.h>
#include <roapi.h>
#include <winstring.h>
#undef GetCurrentTime
#include <filesystem>
#include <fstream>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Windows.UI.h>
#include <winrt/Microsoft.UI.Interop.h>
#include <winrt/Microsoft.UI.Content.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Hosting.h>
#include <winrt/Microsoft.UI.Xaml.Input.h>
#include <winrt/Microsoft.UI.Xaml.Media.h>

using namespace winrt;
namespace xaml = Microsoft::UI::Xaml;
namespace fs = std::filesystem;

namespace
{
    using Factory = HRESULT(__stdcall*)(HSTRING, ::IActivationFactory**);
    Factory factory{};
    char const* stage = "activation";

    int32_t __stdcall activate(void* id, guid const& iid, void** result) noexcept
    {
        *result = nullptr;
        uint32_t length{};
        auto name = WindowsGetStringRawBuffer(static_cast<HSTRING>(id), &length);
        if (!std::wstring_view(name, length).starts_with(L"Microsoft.UI.Xaml."))
            return RoGetActivationFactory(static_cast<HSTRING>(id), iid, result);
        com_ptr<::IActivationFactory> value;
        auto hr = factory(static_cast<HSTRING>(id), value.put());
        return FAILED(hr) ? hr : value->QueryInterface(iid, result);
    }

    fs::path module_path(HMODULE module)
    {
        wchar_t path[32768];
        auto length = GetModuleFileNameW(module, path, ARRAYSIZE(path));
        check_bool(length && length < ARRAYSIZE(path));
        return path;
    }

    LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
    {
        if (message == WM_CLOSE)
        {
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(window, message, wparam, lparam);
    }

    void show(HINSTANCE instance, HMODULE dll, fs::path const& report)
    {
        WNDCLASSW type{};
        type.hInstance = instance;
        type.lpfnWndProc = window_proc;
        type.lpszClassName = L"WinUICandidate";
        type.hCursor = LoadCursor(nullptr, IDC_ARROW);
        check_bool(RegisterClassW(&type));
        auto window = check_pointer(CreateWindowW(type.lpszClassName, L"WinUI candidate  |  Click the tile to change color",
            WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT,
            540, 340, nullptr, nullptr, instance, nullptr));

        xaml::ResourceDictionary theme;
        stage = "theme";
        theme.Source(winrt::Windows::Foundation::Uri(L"ms-appx:///System/ThemeResources.xaml"));
        stage = "tile";
        auto tile = theme.Lookup(box_value(L"Tile")).as<xaml::Controls::Border>();
        theme.Remove(box_value(L"Tile"));
        auto brush = [&](wchar_t const* key) {
            return theme.Lookup(box_value(hstring(key))).as<xaml::Media::SolidColorBrush>();
        };
        stage = "brush";
        auto first = brush(L"Accent"), second = brush(L"Alternate");
        tile.Background(first);
        stage = "input";
        auto token = tile.Tapped([first, second](auto const& sender, auto const&) {
            auto border = sender.template as<xaml::Controls::Border>();
            border.Background(border.Background() == first ? second : first);
        });
        xaml::Hosting::DesktopWindowXamlSource source;
        stage = "initialize";
        source.Initialize(Microsoft::UI::GetWindowIdFromWindow(window));
        stage = "content";
        source.Content(tile);
        RECT bounds{};
        check_bool(GetClientRect(window, &bounds));
        source.SiteBridge().MoveAndResize({ 0, 0, bounds.right, bounds.bottom });
        stage = "show";
        source.SiteBridge().Show();
        ShowWindow(window, SW_SHOW);
        if (!report.empty()) SetTimer(window, 1, 50, nullptr);
        auto deadline = GetTickCount64() + 15000;
        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0)
        {
            if (!report.empty() && msg.message == WM_TIMER)
            {
                if (GetTickCount64() > deadline) throw hresult_error(HRESULT_FROM_WIN32(ERROR_TIMEOUT));
                if (tile.IsLoaded() && tile.ActualWidth() > 0 && tile.XamlRoot().ContentIsland().IsConnected())
                {
                    auto themeFile = module_path(nullptr).parent_path() / L"System" / L"ThemeResources.xbf";
                    if (GetModuleHandleW(L"Microsoft.UI.Xaml.dll") || !fs::exists(themeFile))
                        throw hresult_error(E_UNEXPECTED);
                    auto color = first.Color();
                    std::ofstream log(report);
                    log << module_path(dll).string() << '\n' << themeFile.string() << '\n'
                        << +color.R << ',' << +color.G << ',' << +color.B << '\n'
                        << "debugger=" << IsDebuggerPresent() << '\n';
                    if (!log) throw hresult_error(E_FAIL);
                    break;
                }
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        tile.Tapped(token);
        source.Content(nullptr);
        source.Close();
        DestroyWindow(window);
    }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) try
{
    init_apartment(apartment_type::single_threaded);
    auto local = module_path(nullptr).parent_path() / L"WinUI.Candidate.dll";
    auto dll = check_pointer(LoadLibraryExW(local.c_str(), nullptr, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS | LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR));
    factory = reinterpret_cast<Factory>(check_pointer(GetProcAddress(dll, "DllGetActivationFactory")));
    winrt_activation_handler = activate;
    {
        stage = "queue";
        auto queue = Microsoft::UI::Dispatching::DispatcherQueueController::CreateOnCurrentThread();
        stage = "manager";
        auto manager = xaml::Hosting::WindowsXamlManager::InitializeForCurrentThread();
        wchar_t path[32768]{};
        GetEnvironmentVariableW(L"WINUI_SAMPLE_REPORT", path, ARRAYSIZE(path));
        show(instance, dll, path);
        manager.Close();
        stage = "shutdown";
        queue.ShutdownQueue();
    }
    clear_factory_cache();
    winrt_activation_handler = nullptr;
    uninit_apartment();
    return 0;
}
catch (...)
{
    auto const error = to_hresult();
    wchar_t path[32768]{};
    if (GetEnvironmentVariableW(L"WINUI_SAMPLE_REPORT", path, ARRAYSIZE(path)))
        std::ofstream(fs::path(path)) << "failure during " << stage << ": " << std::hex << error.value << '\n';
    return error;
}
