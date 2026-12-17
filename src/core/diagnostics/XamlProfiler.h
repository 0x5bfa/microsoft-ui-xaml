// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <cstdint>
#include <string_view>

namespace mux::runtime
{
    enum class StoryboardOperation
    {
        BeginRequested, BeginFailed, Begin, Observed, PauseRequested, ResumeRequested, StopRequested, Destroyed
    };

    bool storyboard_profiler_enabled() noexcept;
    void name_profiled_storyboard(void const* storyboard, std::wstring_view name) noexcept;
    void profile_storyboard(void const* storyboard, StoryboardOperation operation,
        wchar_t const* state, bool paused, bool scheduled, uint32_t children) noexcept;
}
