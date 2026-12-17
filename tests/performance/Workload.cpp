// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "ScrollInput.h"
#include <psapi.h>
#include <fstream>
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

    using Object = winrt::Windows::Foundation::IInspectable;
    using Items = winrt::Windows::Foundation::Collections::IVector<Object>;

    Items load_items()
    {
        // TestData.cs fields are bound by vector index in the native data templates.
        std::ifstream input(module_path(nullptr).parent_path() / L"Sightings.tsv");
        input.exceptions(std::ios::badbit);
        auto rows = single_threaded_vector<Object>();
        std::string line;
        while (std::getline(input, line))
        {
            auto first = line.find('\t');
            auto last = line.rfind('\t');
            if (first == last || last == line.size() - 1) throw hresult_invalid_argument(L"Invalid sightings row.");
            auto row = single_threaded_observable_vector<Object>();
            row.Append(box_value(to_hstring(line.substr(0, first))));
            row.Append(box_value(to_hstring(line.substr(first + 1, last - first - 1))));
            row.Append(box_value(to_hstring(line.substr(last + 1))));
            row.Append(box_value(L"0"));
            rows.Append(row);
        }
        if (rows.Size() != 1994) throw hresult_error(E_UNEXPECTED, L"Expected all 1994 rows in Sightings.tsv.");
        return rows;
    }

    void scroll(xaml::FrameworkElement const& root, Items const& rows, bool horizontal,
        HWND window, std::wstring const& input)
    {
        auto control = root.as<controls::Grid>().Children().GetAt(0);
        auto viewer = control.try_as<controls::ScrollViewer>();
        xaml::UIElement first{ nullptr };
        if (viewer)
        {
            first = viewer.Content().as<controls::ItemsRepeater>().TryGetElement(0);
        }
        else
        {
            auto list = control.as<controls::ListViewBase>();
            viewer = list.as<controls::IControlProtected>().GetTemplateChild(L"ScrollViewer").as<controls::ScrollViewer>();
            list.SelectedIndex(0);
            first = list.ContainerFromIndex(0).as<xaml::UIElement>();
        }
        if (!first) throw hresult_error(E_UNEXPECTED, L"Missing initial scrolling item.");
        auto size = first.RenderSize();
        double line = horizontal ? size.Width : size.Height;
        auto page = horizontal ? viewer.ViewportWidth() : viewer.ViewportHeight();
        auto extent = [&] { return horizontal ? viewer.ScrollableWidth() : viewer.ScrollableHeight(); };
        auto offset = [&] { return horizontal ? viewer.HorizontalOffset() : viewer.VerticalOffset(); };
        if (!(line > 0 && page > 0 && extent() > page)) throw hresult_error(E_UNEXPECTED, L"Missing scroll extent.");

        // Match ScrollingScenario's three activations, then five line and ten page
        // operations in both directions, starting at each end of the data set.
        auto row = rows.GetAt(0).as<Items>();
        if (input != L"Direct") return scroll_input(window, input, horizontal, root, viewer, row);
        for (int i = 1; i <= 3; ++i)
        {
            row.SetAt(3, box_value(to_hstring(i)));
            root.UpdateLayout();
        }
        auto move = [&](double target)
        {
            if (horizontal) viewer.ChangeView(target, nullptr, nullptr, true);
            else viewer.ChangeView(nullptr, target, nullptr, true);
            root.UpdateLayout();
        };
        auto roundTrip = [&](double step, int count)
        {
            auto start = offset();
            for (int i = 0; i < count; ++i) move(offset() + step);
            auto turn = offset();
            if ((turn - start) * step <= 0) throw hresult_error(E_UNEXPECTED, L"Scroll did not move forward.");
            for (int i = 0; i < count; ++i) move(offset() - step);
            if ((turn - offset()) * step <= 0) throw hresult_error(E_UNEXPECTED, L"Scroll did not return.");
        };
        for (auto direction : { 1, -1 })
        {
            move(direction > 0 ? 0. : extent());
            roundTrip(direction * line, 5);
            roundTrip(direction * page, 10);
        }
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

    void measure(std::wstring const& scenario, Measurement& result, std::wstring const& input)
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
        Items rows{ nullptr };
        if (scenario.ends_with(L"ItemsRepeater") || scenario.ends_with(L"ListView") || scenario == L"GridView")
        {
            rows = load_items();
            auto control = root.as<controls::Grid>().Children().GetAt(0);
            if (auto viewer = control.try_as<controls::ScrollViewer>())
                viewer.Content().as<controls::ItemsRepeater>().ItemsSource(rows);
            else control.as<controls::ListViewBase>().ItemsSource(rows);
        }
        if (!rows && input != L"Direct") throw hresult_invalid_argument(L"Input requires a scrolling scenario.");
        source.Content(root);
        check_bool(GetClientRect(window, &bounds));
        auto bridge = source.SiteBridge();
        bridge.MoveAndResize({ 0, 0, bounds.right, bounds.bottom });
        bridge.Show();
        ShowWindow(window, input == L"Direct" ? SW_SHOWNOACTIVATE : SW_SHOW);
        // No polling timer: the first completed layout may arrive during ShowWindow.
        while (!root.IsLoaded() || root.ActualWidth() <= 0 || root.ActualHeight() <= 0 ||
            !root.XamlRoot() || !root.XamlRoot().ContentIsland().IsConnected()) dispatch();
        result.ready = tick();
        verify(scenario, root);
        if (rows)
        {
            auto start = tick();
            scroll(root, rows, !scenario.starts_with(L"Vertical"), window, input);
            result.work = tick() - start;
        }

        PROCESS_MEMORY_COUNTERS_EX counters{ sizeof(PROCESS_MEMORY_COUNTERS_EX) };
        check_bool(GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters)));
        result.peakWorkingSet = counters.PeakWorkingSetSize;
        result.privateBytes = counters.PrivateUsage;
        source.Content(nullptr);
        source.Close();
        check_bool(DestroyWindow(window));
    }
}

void execute(std::wstring const& scenario, Measurement& result, std::wstring const& input)
{
    init_apartment(apartment_type::single_threaded);
    {
        auto queue = Microsoft::UI::Dispatching::DispatcherQueueController::CreateOnCurrentThread();
        {
            auto manager = xaml::Hosting::WindowsXamlManager::InitializeForCurrentThread();
            measure(scenario, result, input);
            manager.Close();
        }
        queue.ShutdownQueue();
    }
    clear_factory_cache();
    uninit_apartment();
}
