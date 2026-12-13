// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Workload.h"
#include <psapi.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Graphics.h>
#include <winrt/Microsoft.UI.Interop.h>
#include <winrt/Microsoft.UI.Content.h>
#include <winrt/Microsoft.UI.Dispatching.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.Hosting.h>

using namespace winrt;
namespace xaml = Microsoft::UI::Xaml;
namespace controls = xaml::Controls;

std::filesystem::path module_path(HMODULE module)
{
    wchar_t path[32768];
    auto length = GetModuleFileNameW(module, path, ARRAYSIZE(path));
    check_bool(length && length < ARRAYSIZE(path));
    return path;
}

namespace
{
    LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
    {
        if (message == WM_CLOSE)
        {
            PostQuitMessage(ERROR_CANCELLED);
            return 0;
        }
        return DefWindowProcW(window, message, wparam, lparam);
    }

    void dispatch()
    {
        MSG message{};
        auto status = GetMessageW(&message, nullptr, 0, 0);
        if (status == -1) throw_last_error();
        if (!status) throw hresult_canceled();
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    xaml::FrameworkElement load(std::wstring const& scenario)
    {
        xaml::ResourceDictionary resources;
        resources.Source(Windows::Foundation::Uri(L"ms-appx:///System/" + scenario + L".xaml"));
        auto key = box_value(L"Root");
        auto root = resources.Lookup(key).as<xaml::FrameworkElement>();
        resources.Remove(key);
        if (scenario == L"CommonControlsPGO")
        {
            auto homeKey = box_value(L"Home");
            auto page = resources.Lookup(homeKey).as<controls::Page>();
            resources.Remove(homeKey);
            auto items = single_threaded_observable_vector<Windows::Foundation::IInspectable>();
            items.Append(box_value(L"Item 1"));
            items.Append(box_value(L"Item 2"));
            for (auto const& control : page.Content().as<controls::StackPanel>().Children())
            {
                if (auto list = control.try_as<controls::ListView>()) list.ItemsSource(items);
                if (auto scroll = control.try_as<controls::ScrollViewer>())
                    for (auto const& child : scroll.Content().as<controls::StackPanel>().Children())
                        if (auto repeater = child.try_as<controls::ItemsRepeater>()) repeater.ItemsSource(items);
            }
            auto navigation = root.as<controls::Grid>().Children().GetAt(0).as<controls::NavigationView>();
            navigation.Content().as<controls::Frame>().Content(page);
        }
        return root;
    }

    void verify(std::wstring const& scenario, xaml::FrameworkElement const& root)
    {
        auto runtime = check_pointer(GetModuleHandleW(L"WinUI.Candidate.dll"));
        auto directory = module_path(nullptr).parent_path();
        if (GetModuleHandleW(L"Microsoft.UI.Xaml.dll") || module_path(runtime) != directory / L"WinUI.Candidate.dll" ||
            !std::filesystem::exists(directory / L"System" / (scenario + L".xbf")))
            throw hresult_error(E_UNEXPECTED, L"Expected a local WinUI runtime and scenario XBF.");
        if (scenario == L"ButtonApp" || scenario == L"TextBlockApp")
        {
            auto grid = root.as<controls::Grid>();
            if (grid.RowDefinitions().Size() != 15 || grid.ColumnDefinitions().Size() != 15 || grid.Children().Size() != 225)
                throw hresult_error(E_UNEXPECTED, L"Expected the full 15 by 15 performance grid.");
            if (scenario == L"TextBlockApp")
                for (auto const& cell : grid.Children())
                    if (cell.as<controls::Canvas>().Children().Size() != 5) throw hresult_error(E_UNEXPECTED);
        }
    }

    void measure(std::wstring const& scenario, Measurement& result)
    {
        WNDCLASSW type{};
        type.hInstance = GetModuleHandleW(nullptr);
        type.lpfnWndProc = window_proc;
        type.lpszClassName = L"WinUIPerformance";
        type.hCursor = LoadCursor(nullptr, IDC_ARROW);
        check_bool(RegisterClassW(&type));
        RECT bounds{ 0, 0, 1280, 800 };
        check_bool(AdjustWindowRect(&bounds, WS_OVERLAPPEDWINDOW, FALSE));
        auto window = check_pointer(CreateWindowW(type.lpszClassName, scenario.c_str(), WS_OVERLAPPEDWINDOW,
            CW_USEDEFAULT, CW_USEDEFAULT, bounds.right - bounds.left, bounds.bottom - bounds.top,
            nullptr, nullptr, type.hInstance, nullptr));

        xaml::Hosting::DesktopWindowXamlSource source;
        source.Initialize(Microsoft::UI::GetWindowIdFromWindow(window));
        auto root = load(scenario);
        source.Content(root);
        check_bool(GetClientRect(window, &bounds));
        auto bridge = source.SiteBridge();
        bridge.MoveAndResize({ 0, 0, bounds.right, bounds.bottom });
        bridge.Show();
        ShowWindow(window, SW_SHOWNOACTIVATE);
        // No polling timer: the first completed layout may arrive during ShowWindow.
        while (!root.IsLoaded() || root.ActualWidth() <= 0 || root.ActualHeight() <= 0 ||
            !root.XamlRoot() || !root.XamlRoot().ContentIsland().IsConnected()) dispatch();
        result.ready = tick();
        verify(scenario, root);

        PROCESS_MEMORY_COUNTERS_EX counters{ sizeof(PROCESS_MEMORY_COUNTERS_EX) };
        check_bool(GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters)));
        result.peakWorkingSet = counters.PeakWorkingSetSize;
        result.privateBytes = counters.PrivateUsage;
        source.Content(nullptr);
        source.Close();
        check_bool(DestroyWindow(window));
    }
}

void execute(std::wstring const& scenario, Measurement& result)
{
    init_apartment(apartment_type::single_threaded);
    {
        auto queue = Microsoft::UI::Dispatching::DispatcherQueueController::CreateOnCurrentThread();
        {
            auto manager = xaml::Hosting::WindowsXamlManager::InitializeForCurrentThread();
            measure(scenario, result);
            manager.Close();
        }
        queue.ShutdownQueue();
    }
    clear_factory_cache();
    uninit_apartment();
}
