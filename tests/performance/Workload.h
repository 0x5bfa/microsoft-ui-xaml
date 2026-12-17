// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#define NOMINMAX
#include <windows.h>
#undef GetCurrentTime
#include <cstdint>
#include <filesystem>
#include <string>

struct Measurement
{
    int64_t ready{}, elapsed{}, work{};
    uint64_t cpu{}, peakWorkingSet{}, privateBytes{};
};

inline int64_t tick()
{
    LARGE_INTEGER value{};
    QueryPerformanceCounter(&value);
    return value.QuadPart;
}

std::filesystem::path module_path(HMODULE module);
void execute(std::wstring const& scenario, Measurement& result, std::wstring const& input);
