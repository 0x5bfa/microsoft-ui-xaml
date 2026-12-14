// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Workload.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>
#include <winrt/base.h>

namespace
{
    using namespace winrt;

    unsigned positive(std::wstring const& text)
    {
        if (text.empty() || text.find_first_not_of(L"0123456789") != std::wstring::npos)
            throw hresult_invalid_argument();
        auto value = std::stoul(text);
        if (!value || value == INFINITE) throw hresult_invalid_argument();
        return value;
    }

    struct Results
    {
        explicit Results(HANDLE mapping) :
            data(static_cast<Measurement*>(check_pointer(MapViewOfFile(mapping, FILE_MAP_WRITE, 0, 0, sizeof(Measurement))))) {}
        ~Results() { UnmapViewOfFile(data); }
        Results(Results const&) = delete;
        Results& operator=(Results const&) = delete;
        Measurement* data;
    };

    Measurement launch(std::wstring const& scenario, unsigned timeout, std::wstring const& input)
    {
        GUID id{};
        check_hresult(CoCreateGuid(&id));
        wchar_t name[40]{};
        check_bool(StringFromGUID2(id, name, ARRAYSIZE(name)));
        handle mapping{ check_pointer(CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
            0, sizeof(Measurement), name)) };
        Results results(mapping.get());
        auto executable = module_path(nullptr);
        auto command = L"\"" + executable.native() + L"\" --worker " + scenario + L" " + name + L" " + input;
        STARTUPINFOW startup{ sizeof(STARTUPINFOW) };
        PROCESS_INFORMATION process{};
        auto start = tick();
        check_bool(CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
            executable.parent_path().c_str(), &startup, &process));
        handle child{ process.hProcess }, thread{ process.hThread };
        auto wait = WaitForSingleObject(child.get(), timeout);
        if (wait != WAIT_OBJECT_0)
        {
            auto error = wait == WAIT_TIMEOUT ? ERROR_TIMEOUT : GetLastError();
            if (TerminateProcess(child.get(), error)) WaitForSingleObject(child.get(), 5000);
            throw hresult_error(HRESULT_FROM_WIN32(error));
        }

        auto end = tick();
        DWORD exitCode{};
        check_bool(GetExitCodeProcess(child.get(), &exitCode));
        if (exitCode != 0) throw hresult_error(FAILED(HRESULT(exitCode)) ? HRESULT(exitCode) : E_FAIL);
        auto sample = *results.data;
        if (sample.ready <= start || sample.ready > end || !sample.peakWorkingSet)
            throw hresult_error(E_UNEXPECTED, L"The worker did not publish a complete measurement.");
        FILETIME created{}, exited{}, kernel{}, user{};
        check_bool(GetProcessTimes(child.get(), &created, &exited, &kernel, &user));
        auto time = [](FILETIME t) { return (uint64_t(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
        sample.cpu = time(kernel) + time(user);
        sample.ready -= start;
        sample.elapsed = end - start;
        return sample;
    }

    int run(std::wstring const& scenario, unsigned count, unsigned timeout, std::filesystem::path const& directory,
        std::wstring const& configuration, std::wstring const& input)
    {
        std::filesystem::create_directories(directory);
        auto stem = input == L"Direct" ? scenario : scenario + L"." + input;
        auto file = directory / (stem + L".csv");
        auto pending = directory / (stem + L"." + std::to_wstring(GetCurrentProcessId()) + L".partial");
        std::ofstream csv;
        csv.exceptions(std::ios::badbit | std::ios::failbit);
        csv.open(pending);
        csv << "scenario,configuration,iteration,ready_ms,lifecycle_ms,cpu_ms,workload_ms,peak_working_set_bytes,private_bytes,input\n"
            << std::fixed << std::setprecision(3);
        LARGE_INTEGER frequency{};
        check_bool(QueryPerformanceFrequency(&frequency));
        auto ms = [=](int64_t ticks) { return 1000.0 * double(ticks) / double(frequency.QuadPart); };
        std::vector<double> startup;
        for (unsigned i = 0; i < count; ++i)
        {
            auto sample = launch(scenario, timeout, input);
            startup.push_back(ms(sample.ready));
            csv << to_string(scenario) << ',' << to_string(configuration) << ',' << i + 1 << ',' << startup.back()
                << ',' << ms(sample.elapsed) << ',' << double(sample.cpu) / 10000.0 << ',' << ms(sample.work)
                << ',' << sample.peakWorkingSet << ',' << sample.privateBytes << ',' << to_string(input) << std::endl;
        }
        csv.close();
        check_bool(MoveFileExW(pending.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH));
        std::sort(startup.begin(), startup.end());
        auto median = (startup[(count - 1) / 2] + startup[count / 2]) * .5;
        auto p95 = startup[size_t(std::ceil(.95 * count)) - 1];
        std::wprintf(L"%ls   %u launches   ready median %.3f ms   p95 %.3f ms   %ls\n",
            scenario.c_str(), count, median, p95, file.c_str());
        return 0;
    }
}

int wmain(int argc, wchar_t** argv) try
{
    bool worker = argc == 5 && std::wstring_view(argv[1]) == L"--worker";
    if (!worker && argc != 6 && argc != 7)
    {
        std::fwprintf(stderr, L"Usage: WinUI.Performance scenario launchCount timeoutMs outputDirectory configuration [Direct|Keyboard|Mouse|Touch|Gamepad]\n");
        return 2;
    }
    std::wstring scenario = argv[worker ? 2 : 1];
    if (scenario.empty() || scenario.find_first_not_of(L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789") != std::wstring::npos)
        throw winrt::hresult_invalid_argument();
    std::wstring input = worker ? argv[4] : argc == 7 ? argv[6] : L"Direct";
    if (input != L"Direct" && input != L"Keyboard" && input != L"Mouse" && input != L"Touch" && input != L"Gamepad")
        throw winrt::hresult_invalid_argument(L"Unknown performance input.");
    if (worker)
    {
        winrt::handle mapping{ winrt::check_pointer(OpenFileMappingW(FILE_MAP_WRITE, FALSE, argv[3])) };
        Results results(mapping.get());
        execute(scenario, *results.data, input);
        return 0;
    }
    return run(scenario, positive(argv[2]), positive(argv[3]), argv[4], argv[5], input);
}
catch (...)
{
    auto code = winrt::to_hresult();
    std::fwprintf(stderr, L"Performance run failed (0x%08X)  %ls\n", unsigned(code.value), winrt::to_message().c_str());
    return code.value;
}
