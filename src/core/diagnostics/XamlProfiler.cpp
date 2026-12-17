// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "XamlProfiler.h"

#include <Windows.h>
#include <evntrace.h>
#include <TraceLoggingProvider.h>
#include <algorithm>
#include <array>
#include <memory>
#include <unordered_map>

TRACELOGGING_DEFINE_PROVIDER(g_xamlProfiler, "Microsoft-Windows-XAML-Profiler",
    (0xa1b2c3d4, 0xe5f6, 0x4a5b, 0x9c, 0x8d, 0x7e, 0x6f, 0x5a, 0x4b, 0x3c, 0x2d));

namespace
{
    struct ProfilerRegistration
    {
        ProfilerRegistration() noexcept { TraceLoggingRegister(g_xamlProfiler); }
        ~ProfilerRegistration() { TraceLoggingUnregister(g_xamlProfiler); }
    } registration;

    struct StoryboardState
    {
        uint64_t id{}, run{}, lastObservation{};
        wchar_t const* lastState{};
        bool lastScheduled{};
        std::array<wchar_t, 129> name{};
    };

    SRWLOCK storyboardLock = SRWLOCK_INIT;
    struct StoryboardLock
    {
        StoryboardLock() noexcept { AcquireSRWLockExclusive(&storyboardLock); }
        ~StoryboardLock() { ReleaseSRWLockExclusive(&storyboardLock); }
    };

    using Storyboards = std::unordered_map<void const*, StoryboardState>;
    // Release the table with its final storyboard. There is no static
    // container destructor competing with storyboard teardown during unload.
    Storyboards* storyboards{};
    uint64_t nextId{};

    StoryboardState& storyboard_state(void const* storyboard)
    {
        if (storyboards) return (*storyboards)[storyboard];
        auto pending = std::make_unique<Storyboards>();
        auto& state = (*pending)[storyboard];
        storyboards = pending.release();
        return state;
    }

    constexpr wchar_t const* operations[]{
        L"BeginRequested", L"BeginFailed", L"Begin", L"Observed", L"PauseRequested",
        L"ResumeRequested", L"StopRequested", L"Destroyed"
    };
}

namespace mux::runtime
{
    bool storyboard_profiler_enabled() noexcept
    {
        return TraceLoggingProviderEnabled(g_xamlProfiler, TRACE_LEVEL_VERBOSE, 0);
    }

    void name_profiled_storyboard(void const* storyboard, std::wstring_view text) noexcept
    {
        try
        {
            StoryboardLock lock;
            auto& name = storyboard_state(storyboard).name;
            name.fill(0);
            if (text.size() < name.size())
            {
                std::copy(text.begin(), text.end(), name.begin());
                return;
            }
            size_t length = name.size() - 4;
            if (text[length - 1] >= 0xd800 && text[length - 1] <= 0xdbff) --length;
            std::copy_n(text.begin(), length, name.begin());
            std::fill_n(name.begin() + length, 3, L'.');
        }
        catch (...) { /* Profiling must never fail XAML loading. */ }
    }

    void profile_storyboard(void const* storyboard, StoryboardOperation operation,
        wchar_t const* state, bool paused, bool scheduled, uint32_t children) noexcept
    {
        bool enabled = storyboard_profiler_enabled();
        bool destroyed = operation == StoryboardOperation::Destroyed;
        bool beginning = operation == StoryboardOperation::BeginRequested;
        if (!enabled && !destroyed && !beginning) return;

        try
        {
            StoryboardState entry;
            {
                StoryboardLock lock;
                StoryboardState* found{};
                if (storyboards)
                    if (auto it = storyboards->find(storyboard); it != storyboards->end()) found = &it->second;
                if (!found && (destroyed || !enabled)) return;
                if (!found) found = &storyboard_state(storyboard);

                if (enabled && !destroyed && !found->id) found->id = ++nextId;
                if (beginning && found->id)
                {
                    ++found->run;
                    found->lastState = nullptr;
                }
                if (operation == StoryboardOperation::Observed)
                {
                    auto now = GetTickCount64();
                    if (found->lastState == state && found->lastScheduled == scheduled &&
                        now - found->lastObservation < 1000) return;
                    found->lastState = state;
                    found->lastScheduled = scheduled;
                    found->lastObservation = now;
                }
                entry = *found;
                if (destroyed)
                {
                    storyboards->erase(storyboard);
                    if (storyboards->empty())
                    {
                        delete storyboards;
                        storyboards = nullptr;
                    }
                }
            }
            if (!enabled || !entry.id) return;
            TraceLoggingWrite(g_xamlProfiler, "StoryboardActivity",
                TraceLoggingUInt64(entry.id, "StoryboardId"),
                TraceLoggingUInt64(reinterpret_cast<uintptr_t>(storyboard), "ObjectAddress"),
                TraceLoggingUInt64(entry.run, "RunId"),
                TraceLoggingWideString(operations[static_cast<unsigned>(operation)], "Operation"),
                TraceLoggingWideString(destroyed ? L"" : entry.name.data(), "Name"),
                TraceLoggingWideString(state, "State"),
                TraceLoggingBoolean(paused, "IsPaused"),
                TraceLoggingBoolean(false, "HasIndependentAnimation"),
                TraceLoggingBoolean(scheduled, "IsInTimeManager"),
                TraceLoggingUInt32(children, "ChildCount"),
                TraceLoggingLevel(TRACE_LEVEL_VERBOSE));
        }
        catch (...) { /* Profiling must never change storyboard playback. */ }
    }
}
